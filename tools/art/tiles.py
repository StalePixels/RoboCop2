#!/usr/bin/env python3
"""Paints the tiles of the three platform stages: art/stage0/*.png and art/stage36/*.png.

    tools/masks.py png stage0 stage36 --force ; python3 tools/art/tiles.py ; tools/masks.py make stage0 stage36
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from light import around, load, rgb, save, shade

ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'art')

#            deep          dark          shade         middle        light         dots
SLUDGE = (rgb(0, 1, 0), rgb(1, 1, 0), rgb(2, 2, 1), rgb(2, 3, 1), rgb(3, 3, 1), rgb(1, 2, 0))
RUST = (rgb(1, 0, 0), rgb(2, 1, 0), rgb(4, 2, 0), rgb(5, 3, 1), rgb(6, 4, 1), rgb(2, 1, 0))
BRICK = (rgb(1, 0, 0), rgb(2, 0, 0), rgb(3, 1, 0), rgb(4, 1, 0), rgb(5, 2, 1), rgb(2, 0, 0))
WOOD = (rgb(1, 0, 0), rgb(2, 1, 0), rgb(4, 2, 0), rgb(5, 3, 0), rgb(6, 4, 1), rgb(3, 1, 0))
PLANT = (rgb(0, 1, 0), rgb(0, 2, 0), rgb(1, 4, 0), rgb(1, 5, 0), rgb(3, 6, 0), rgb(0, 3, 0))
STEEL = (rgb(0, 0, 0), rgb(1, 1, 1), rgb(3, 3, 1), rgb(4, 4, 2), rgb(6, 6, 3), rgb(2, 2, 1))
PIPE = (rgb(0, 0, 1), rgb(0, 1, 1), rgb(1, 3, 2), rgb(2, 4, 2), rgb(4, 6, 3), rgb(1, 2, 1))
SPARK = (rgb(0, 0, 1), rgb(1, 0, 2), rgb(3, 5, 3), rgb(6, 7, 3), rgb(7, 7, 3), rgb(0, 3, 3))
RED = (rgb(1, 0, 0), rgb(3, 0, 0), rgb(5, 0, 0), rgb(7, 1, 0), rgb(7, 4, 1), rgb(4, 0, 0))
GREEN = (rgb(0, 1, 0), rgb(0, 2, 0), rgb(0, 5, 1), rgb(1, 7, 1), rgb(5, 7, 2), rgb(0, 3, 0))
LADDER = (rgb(0, 0, 0), rgb(1, 1, 0), rgb(4, 3, 0), rgb(6, 5, 0), rgb(7, 7, 1), rgb(2, 2, 0))

BREW = (rgb(0, 0, 1), rgb(0, 1, 1), rgb(1, 2, 2), rgb(2, 3, 2), rgb(2, 3, 2), rgb(1, 1, 1))
COPPER = (rgb(1, 0, 0), rgb(3, 1, 0), rgb(5, 2, 0), rgb(6, 3, 1), rgb(7, 5, 2), rgb(3, 1, 0))
BEAM = (rgb(0, 0, 0), rgb(1, 1, 1), rgb(3, 2, 1), rgb(4, 3, 1), rgb(6, 5, 2), rgb(2, 1, 1))
VAT = (rgb(0, 0, 0), rgb(1, 0, 0), rgb(4, 3, 1), rgb(5, 4, 1), rgb(7, 6, 2), rgb(2, 1, 0))
LIQUID = (rgb(0, 1, 0), rgb(1, 2, 0), rgb(4, 5, 0), rgb(6, 6, 1), rgb(7, 7, 2), rgb(2, 3, 0))

OFFICE = (rgb(0, 0, 1), rgb(1, 1, 1), rgb(2, 2, 2), rgb(3, 3, 2), rgb(3, 3, 2), rgb(1, 1, 2))
CORNICE = (rgb(0, 0, 0), rgb(1, 1, 1), rgb(4, 4, 2), rgb(5, 5, 2), rgb(7, 7, 3), rgb(2, 2, 1))
SIGN = (rgb(0, 0, 1), rgb(0, 0, 2), rgb(5, 6, 3), rgb(7, 7, 3), rgb(7, 7, 3), rgb(0, 0, 2))
NOTICE = (rgb(1, 0, 0), rgb(3, 0, 0), rgb(6, 6, 1), rgb(7, 7, 1), rgb(7, 7, 2), rgb(3, 0, 0))
ART_1 = (rgb(1, 0, 1), rgb(2, 0, 1), rgb(5, 2, 1), rgb(6, 4, 1), rgb(7, 6, 2), rgb(3, 1, 1))
LEAF = (rgb(0, 1, 0), rgb(0, 2, 0), rgb(1, 4, 1), rgb(2, 5, 1), rgb(4, 7, 1), rgb(0, 3, 0))
GLASS = (rgb(0, 0, 1), rgb(0, 1, 2), rgb(1, 4, 3), rgb(3, 6, 3), rgb(6, 7, 3), rgb(0, 2, 2))

# (wall, floor rows, floor material, {tile: material of what stands in front of the wall})
def many(**kinds):
    out = {}
    for name, tiles in kinds.items():
        for t in tiles.split():
            out[int(t, 16)] = globals()[name]
    return out


STAGES = {
    'stage0/stage0': (SLUDGE, 9, RUST, set(range(0x01, 0x16)) | {0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B}, many(
        RUST='01 02 06 07 08 0e 0f 10 11 12 13 14 15 36 37 38 39 3a 3b', BRICK='03 09 0a 0b 0c 0d 1e 20 21 22 23 25 2b 2c',
        STEEL='16 17 18 19 1a 1b 26 27 40 41 48', WOOD='1d 1f 24 2f 30 32 4a 4b', PLANT='33 34 35 3d 42 43 4c 4d',
        LADDER='04 31 3e 3f', RED='29', GREEN='2a', SPARK='49', SLUDGE='2d 2e 44 45 46')),
    'stage36/stage3': (BREW, 9, BEAM, set(range(0x00, 0x13)), many(
        BEAM='00 01 02 03 0a 0b 0c 0d 0e 0f 10 11 12 1e 1f', LADDER='04 05', COPPER='06 07 20 21 22 23 24 25 26 2f 30 31 3d 44',
        PIPE='13 14 15 16 17 18 19 29 2a 2c 34 35 36 37 38 39 3a 3b 3c', VAT='1c 1d 27 28 2b 32 40 41 42 43', LIQUID='2d 2e',
        RED='08 09', GREEN='1a 1b', STEEL='3e 3f 4f 48 49 4a 4b 4c 4d')),
    'stage36/stage6': (OFFICE, 8, CORNICE, set(range(0x01, 0x10)) | {0x3E, 0x3F}, many(
        CORNICE='01 02 03 04 05 06 07 09 0b 0c 0d 0e 0f 10 11 12 3e 3f 40 41 20 21 22', ART_1='0a 13 14 15 16 27 28 38 39',
        SIGN='1c 1d 1e 1f 23 24', NOTICE='42 26', LEAF='1a 1b 2c 2d 2f 32 36 37 3a 43 48 49', GLASS='29 2a 2b 30 31 33 34 35 25 08',
        STEEL='17 18 3b 44 46 4a 4b', RED='4c 4d 4e 4f')),
}


def paint(p, t, stage):
    wall, rows, floor, on_floor, front = stage
    m = front.get(t, wall)
    out = []
    for y in range(16):
        row = []
        for x in range(16):
            v, n = p[y][x], around(p, x, y, 1, False)
            if t in on_floor and y < rows:
                row.append(shade(p, x, y, floor))
            elif v and n >= 7:
                row.append(wall[3])                 # open wall
            elif not v and n >= 7:
                row.append(wall[5])                 # a speck in it
            elif v and n >= 5 and t in on_floor and y >= rows + 2 and m is floor:
                row.append(wall[3])
            else:
                row.append(shade(p, x, y, m))
        out.append(row)
    return out


def main():
    for name, stage in STAGES.items():
        for run in range(3):
            path = os.path.join(ART, '%s_%d.png' % (name, run))
            px = load(path)
            out = []
            for k in range(len(px) // 16):
                out += paint(px[16 * k:16 * k + 16], 32 * run + k, stage)
            save(path, out)


main()
