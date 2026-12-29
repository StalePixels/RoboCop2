#!/usr/bin/env python3
"""Paints the panel, the three scenes, and the pictures of the messages.

    rm gfx/masks/panel/* ; tools/masks.py png panel --force ; python3 tools/art/large.py panel
    tools/masks.py make panel

The same for scenes and message. A painter needs the original in black and white, and `png`
gives that only when there is no mask.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(1, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
from light import load, pick, rgb, save, tones
from orig import Memory

ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'art')

NIGHT = [rgb(0, 0, 0), rgb(0, 0, 1), rgb(0, 1, 1), rgb(1, 2, 2), rgb(2, 3, 2), rgb(3, 5, 3), rgb(5, 6, 3), rgb(7, 7, 3)]
STEEL = [rgb(0, 0, 0), rgb(0, 1, 1), rgb(1, 2, 2), rgb(2, 3, 2), rgb(3, 4, 3), rgb(4, 5, 3), rgb(6, 6, 3), rgb(7, 7, 3)]
FIRE = [rgb(0, 0, 0), rgb(1, 0, 0), rgb(3, 0, 0), rgb(5, 1, 0), rgb(6, 2, 0), rgb(7, 4, 0), rgb(7, 6, 1), rgb(7, 7, 2)]
SKIN = [rgb(0, 0, 0), rgb(1, 0, 0), rgb(2, 1, 0), rgb(4, 2, 1), rgb(5, 3, 1), rgb(6, 4, 2), rgb(7, 5, 2), rgb(7, 6, 3)]
HOUSE = [rgb(0, 0, 0), rgb(1, 1, 0), rgb(2, 1, 1), rgb(3, 2, 1), rgb(4, 3, 1), rgb(5, 4, 2), rgb(6, 5, 2), rgb(7, 7, 3)]
CAR = [rgb(0, 0, 0), rgb(0, 0, 1), rgb(0, 1, 2), rgb(0, 2, 2), rgb(1, 3, 3), rgb(3, 5, 3), rgb(5, 7, 3), rgb(7, 7, 3)]
CLOTH = [rgb(0, 0, 0), rgb(0, 0, 1), rgb(1, 1, 2), rgb(1, 2, 2), rgb(2, 3, 3), rgb(4, 4, 3), rgb(5, 6, 3), rgb(7, 7, 3)]
SIGN = [rgb(0, 0, 0), rgb(2, 0, 0), rgb(4, 0, 0), rgb(5, 1, 0), rgb(6, 3, 0), rgb(7, 5, 0), rgb(7, 6, 1), rgb(7, 7, 2)]
METAL = [rgb(0, 0, 0), rgb(1, 1, 1), rgb(1, 2, 2), rgb(2, 2, 2), rgb(3, 3, 2), rgb(4, 4, 3), rgb(5, 6, 3), rgb(7, 7, 3)]


def inside(x, y, area):
    """is (x, y) in a polygon?"""
    n, j = False, len(area) - 1
    for i, (xi, yi) in enumerate(area):
        xj, yj = area[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            n = not n
        j = i
    return n


# a scene: the ramp of everything, then areas with a ramp of their own, the last one on top
SCENES = {
    'over': (FIRE, [([(38, 127), (36, 100), (60, 62), (84, 28), (96, 4), (120, 0), (170, 8), (186, 10), (200, 24), (204, 44), (208, 62), (224, 76), (236, 96), (222, 104), (206, 116), (178, 112), (140, 104), (112, 106), (70, 112)], STEEL)]),
    'start': (HOUSE, [([(146, 78), (170, 64), (230, 76), (255, 92), (255, 127), (160, 127)], CAR),
                      ([(26, 52), (32, 40), (40, 30), (42, 4), (56, 0), (70, 6), (74, 26), (84, 38), (92, 52), (92, 66), (104, 82), (108, 104), (108, 127), (44, 127), (42, 90)], STEEL),
                      ([(112, 60), (124, 54), (128, 40), (128, 28), (146, 28), (148, 42), (152, 54), (164, 62), (166, 78), (158, 90), (160, 127), (118, 127), (112, 96)], CLOTH),
                      ([(130, 34), (144, 34), (145, 50), (138, 56), (131, 50)], SKIN)]),
    'lost': (NIGHT, [([(0, 0), (120, 0), (120, 36), (0, 44)], FIRE), ([(0, 76), (6, 44), (120, 40), (124, 127), (0, 127)], CAR),
                     ([(200, 8), (238, 8), (238, 68), (200, 72)], SIGN),
                     ([(90, 14), (132, 0), (158, 0), (190, 60), (176, 127), (124, 127), (118, 60)], STEEL),
                     ([(136, 4), (153, 4), (153, 22), (136, 22)], SKIN)]),
}


def scene(name):
    path = os.path.join(ART, 'scenes', name + '.png')
    p = load(path)
    order = [(y & 15) * 8 + (y >> 4) for y in range(128)]       # where row y is in the file
    t = tones([p[r] for r in order])
    base, areas = SCENES[name]
    out = [None] * 128
    for y in range(128):
        row = []
        for x in range(256):
            m = base
            for area, ramp in areas:
                if inside(x, y, area):
                    m = ramp
            row.append(pick(t[y][x], m))
        out[order[y]] = row
    save(path, out)


def panel():
    path = os.path.join(ART, 'panel', 'panel.png')
    p = load(path)
    t = tones(p)
    windows = [(31, 16, 80, 25), (30, 31, 56, 40), (113, 13, 146, 33), (173, 5, 226, 24), (166, 30, 234, 41)]
    out = []
    for y in range(64):
        row = []
        for x in range(256):
            dark = [w for w in windows if w[0] <= x < w[2] and w[1] <= y < w[3]]
            if dark and p[y][x]:
                row.append(rgb(7, 1, 0) if x < 40 and y < 26 else rgb(7, 2, 3) if 56 <= x < 66 and y < 26 else rgb(1, 7, 1) if x < 38 else pick(t[y][x], METAL) if dark[0][0] in (173, 166) else rgb(7, 6, 0))
            elif dark:
                row.append(0)
            else:
                row.append(pick(t[y][x], NIGHT if y > 34 and 84 < x < 172 else METAL))
        out.append(row)
    save(path, out)


# how light each colour of the original is, from black to white
LIGHT = [0.0, 0.36, 0.45, 0.5, 0.55, 0.72, 0.8, 1.0]
# the attributes of the face and the badge: address in bank 1, cells in a row
COLOURED = {'face': (0xF7E9 + 512, 8), 'badge': (0xFA29 + 960, 15)}


def lights(p, name):
    """how light each pixel is, and if it is red or yellow. Here the paper has colours too."""
    bank = Memory().bank[1]
    at, wide = COLOURED[name]
    a = [[bank[at - 0xC000 + (y >> 3) * wide + (x >> 3)] for x in range(len(p[0]))] for y in range(len(p))]
    c = [[(a[y][x] if v else a[y][x] >> 3) & 7 for x, v in enumerate(r)] for y, r in enumerate(p)]
    return [[LIGHT[v] for v in r] for r in c], [[v in (2, 6) for v in r] for r in c]


def message():
    for name in ('face', 'badge', 'heading'):
        path = os.path.join(ART, 'message', name + '.png')
        p = load(path)
        if name in COLOURED:
            p, warm = lights(p, name)
        t = tones(p)
        out = []
        for y, r in enumerate(t):
            row = []
            for x, v in enumerate(r):
                m = STEEL
                if name == 'face' and y > 38 and (x < 34 or any(warm[y][max(0, x - 3):x + 4])):
                    m = SKIN
                if name == 'heading':
                    m = [rgb(0, 0, 0), rgb(0, 0, 1), rgb(0, 2, 2), rgb(1, 4, 3), rgb(3, 6, 3)] if y < 12 else [rgb(0, 0, 0), rgb(1, 0, 0), rgb(3, 0, 0), rgb(5, 0, 0), rgb(7, 1, 0)]
                row.append(pick(v, m))
            out.append(row)
        save(path, out)


want = sys.argv[1:] or ['panel', 'scenes', 'message']
if 'scenes' in want:
    for n in SCENES:
        scene(n)
if 'panel' in want:
    panel()
if 'message' in want:
    message()
