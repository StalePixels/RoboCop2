#!/usr/bin/env python3
"""The start-up: with the original on the card, Layer 2 has its loading screen, and then
the menu comes, which needs all of the file.
boot.py --download: with no original, over WiFi, at real speed. It takes two minutes.

RC2_HARNESS is the folder of pinesy-harness. RC2_NEX is another NEX than the release.
"""
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if not os.environ.get('RC2_HARNESS'):
    sys.exit('set RC2_HARNESS to the folder of pinesy-harness')
NAME = 'download' if '--download' in sys.argv else 'boot'
OUT = os.path.join(ROOT, 'build', 'test')
os.makedirs(OUT, exist_ok=True)
disk = os.path.join(OUT, 'A.DSK')
shutil.copyfile(os.path.join(ROOT, 'original', 'Robocop 2.dsk'), disk)
env = dict(os.environ, RC2_DISK=disk, PINESY_HARNESS_RUNS=os.path.join(OUT, 'runs'))
env.setdefault('RC2_NEX', os.path.join(ROOT, 'build', 'release', 'RoboCop2.nex'))
r = subprocess.run([sys.executable, os.path.join(env['RC2_HARNESS'], 'run.py'),
                    os.path.join(ROOT, 'test', 'next', NAME + '.scn')], env=env, stdout=subprocess.DEVNULL)
run = os.path.join(OUT, 'runs', NAME, 'latest')
if r.returncode:
    sys.exit('the run failed: ' + run)
from PIL import Image                   # noqa: E402



def wrong(dump, picture, left, top):
    """pixels of a dump of Layer 2 that are not those of a finished picture"""
    ram = open(os.path.join(run, 'dump-%s-ram.bin' % dump), 'rb').read()
    im = Image.open(os.path.join(ROOT, 'art', picture))
    return sum(ram[(top + y) * 256 + left + x] != im.getpixel((x, y)) for y in range(im.height) for x in range(im.width))


bad = wrong('menu', 'message/heading.png', 64, 2)
print('%s: the menu is there, %d of its heading\'s pixels are wrong' % (NAME, bad))
if NAME == 'boot':
    n = min(wrong(d, 'loading/screen.png', 0, 0) for d in ('early', 'load'))
    print('the loading screen: %d of 49152 pixels are wrong' % n)
    bad += n
sys.exit(bad != 0)
