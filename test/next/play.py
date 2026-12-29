#!/usr/bin/env python3
"""Runs play.scn. RC2_HARNESS: the folder of pinesy-harness. RC2_BUILD: debug or release.
RC2_SCN: another scenario of this folder. RC2_NAME: a folder of its own for the results."""
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
if not os.environ.get('RC2_HARNESS'):
    sys.exit('set RC2_HARNESS to the folder of pinesy-harness')
OUT = os.path.join(ROOT, 'build', 'test', os.environ.get('RC2_NAME', ''))
os.makedirs(OUT, exist_ok=True)
disk = os.path.join(OUT, 'B.DSK')
shutil.copyfile(os.path.join(ROOT, 'original', 'Robocop 2.dsk'), disk)
kind = os.environ.get('RC2_BUILD', 'release')
env = dict(os.environ, RC2_DISK=disk, PINESY_HARNESS_RUNS=os.path.join(OUT, 'runs'), RC2_OUT=OUT,
           RC2_NEX=os.path.join(ROOT, 'build', kind, 'RoboCop2.nex'),
           RC2_MAP=os.path.join(ROOT, 'build', kind, 'tmp', 'RoboCop2.map'),
           PINESY_HARNESS_PROBE=os.path.join(ROOT, 'test', 'next', os.environ.get('RC2_SCN', 'play.scn').replace('.scn', '.lua')))
r = subprocess.run([sys.executable, os.path.join(env['RC2_HARNESS'], 'run.py'),
                    os.path.join(ROOT, 'test', 'next', os.environ.get('RC2_SCN', 'play.scn'))], env=env, stdout=subprocess.DEVNULL)
print('run', 'failed' if r.returncode else 'ended')
sys.exit(r.returncode)
