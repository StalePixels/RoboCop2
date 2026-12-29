#!/usr/bin/env python3
"""Does the compiled program on the Next follow the rules? Plays a stage with random keys on
the Next, then runs each pass again on this computer from the same state, and compares.

RC2_HARNESS: the folder of pinesy-harness. RC2_BUILD: debug or release. replay.py [-k] STAGE SEED
-k: compare the recording that is there.
"""
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SIZES = {'uint8_t': 1, 'int8_t': 1, 'uint16_t': 2, 'int16_t': 2, 'thing_t': 32, 'play_t': 29, 'punch_t': 5, 'place_t': 6}
DEFINES = {'SHOTS': 12, 'MEN': 8}


def variables():
    """[(name, 'data' or 'pointer', bytes)] of src/state.c"""
    out = []
    with open(os.path.join(ROOT, 'src', 'state.c')) as f:
        text = re.sub(r'/\*.*?\*/', '', f.read(), flags=re.S)
    for line in re.findall(r'^((?:const )?\w+_t [^;{(]*);', text, re.M):
        line = line.split('=')[0]
        kind, rest = re.match(r'(?:const )?(\w+_t) (.*)', line).groups()
        for d in rest.split(','):
            star, name, count = re.match(r'\s*(\*?)(\w+)(?:\[(\w+)\])?', d).groups()
            n = 1 if count is None else DEFINES.get(count) or int(count)
            out.append((name, 'pointer', 2) if star else (name, 'data', SIZES[kind] * n))
    return out


def main():
    keep = '-k' in sys.argv
    stage, seed = [a for a in sys.argv[1:] if a != '-k']
    kind = os.environ.get('RC2_BUILD', 'release')
    out = os.path.join(ROOT, 'build', 'test', 'replay%s-%s' % (stage, seed))
    os.makedirs(out, exist_ok=True)
    link = os.path.join(ROOT, 'build', kind, 'tmp', 'RoboCop2.map')
    names = variables() + [('keys', 'data', 1), ('new_place', 'data', 1), ('chance_seed', 'data', 2)]
    with open(os.path.join(out, 'names.txt'), 'w') as f:
        f.writelines('%s %d\n' % (n, size) for n, _, size in names)
    if not keep:
        disk = os.path.join(out, 'C.DSK')
        shutil.copyfile(os.path.join(ROOT, 'original', 'Robocop 2.dsk'), disk)
        env = dict(os.environ, RC2_DISK=disk, PINESY_HARNESS_RUNS=os.path.join(out, 'runs'), RC2_OUT=out, RC2_MAP=link,
                   RC2_NEX=os.path.join(ROOT, 'build', kind, 'RoboCop2.nex'), RC2_STAGE=stage, RC2_SEED=seed,
                   RC2_NAMES=os.path.join(out, 'names.txt'),
                   PINESY_HARNESS_PROBE=os.path.join(ROOT, 'test', 'replay', 'replay.lua'))
        r = subprocess.run([sys.executable, os.path.join(os.environ['RC2_HARNESS'], 'run.py'),
                            os.path.join(ROOT, 'test', 'replay', 'replay.scn')], env=env, stdout=subprocess.DEVNULL)
        if r.returncode:
            sys.exit('the run failed')
    where = {}
    for m in re.finditer(r'^_(\w+)\s*=\s*\$(\w+)', open(link).read(), re.M):
        where[m[1]] = int(m[2], 16) & 0xFFFF
    with open(os.path.join(out, 'table.h'), 'w') as f:
        for n, k, size in names:
            f.write('{ "%s", 0x%04X, %d, %d, &%s },\n' % (n, where[n], size, k == 'pointer', n))
    exe = os.path.join(out, 'replay')
    src = os.path.join(ROOT, 'src')
    rules = [os.path.join(src, 'rules', f) for f in sorted(os.listdir(os.path.join(src, 'rules'))) if f.endswith('.c')]
    subprocess.run(['cc', '-fpack-struct=1', '-DREPLAY', '-Wall', '-O1', '-I', out, '-o', exe, os.path.join(ROOT, 'test', 'replay', 'replay.c'),
                    os.path.join(src, 'state.c'), os.path.join(src, 'chance.c'), os.path.join(src, 'shared.c')] + rules, check=True)
    lo, hi = open(os.path.join(out, 'replay.txt')).read().split()
    sys.exit(subprocess.run([exe, os.path.join(out, 'replay.bin'), lo, hi]).returncode)


main()
