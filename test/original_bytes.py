#!/usr/bin/env python3
"""Is anything of the original in the NEX, or in a file that git takes?

Looks for runs of 16 bytes with some variety, and for texts. usage: original_bytes.py [NEX]
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RUN = 16
disk = open(os.path.join(ROOT, 'original', 'Robocop 2.dsk'), 'rb').read()
loader_and_game = disk[256:133120]
seen = {loader_and_game[i:i + RUN] for i in range(len(loader_and_game) - RUN) if len(set(loader_and_game[i:i + RUN])) > 5}
texts = {t for t in re.findall(rb'[A-Z][A-Z ]{9,}[A-Z]', loader_and_game) if b' ' in t}


def look(name, data):
    found, i = [], 0
    while i < len(data) - RUN:
        if data[i:i + RUN] in seen:
            j = i + 1
            while j < len(data) - RUN and data[j:j + RUN] in seen:
                j += 1
            found.append((i, j - i + RUN - 1))
            i = j + RUN
        else:
            i += 1
    said = [t.decode() for t in texts if t in data]
    for at, n in found:
        print('%s: %d bytes of the original at %d: %s' % (name, n, at, data[at:at + 24].hex(' ')))
    for t in said:
        print('%s: the text "%s"' % (name, t))
    return len(found) + len(said)


bad = look('NEX', open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'build', 'release', 'RoboCop2.nex'), 'rb').read())
names = subprocess.run(['git', '-C', ROOT, 'ls-files', '--cached', '--others', '--exclude-standard'], capture_output=True, text=True).stdout.split('\n')
files = [n for n in names if n and not n.startswith('lib/') and os.path.isfile(os.path.join(ROOT, n))]
for n in files:
    bad += look(n, open(os.path.join(ROOT, n), 'rb').read())
print('%d files and the NEX: %d places' % (len(files), bad))
sys.exit(bad != 0)
