#!/usr/bin/env python3
"""Paints the sprites: art/gunmen/*.png and art/men/*.png, and their palette. A picture uses one
group of 16 colours, so it becomes 4-bit tiles. Number 3 of a group is transparent.

    tools/masks.py png gunmen men --force ; python3 tools/art/men.py
    tools/masks.py palette men art/men/s5c.png ; tools/masks.py make gunmen men
"""
import glob
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from light import CLEAR, load, rgb, shade

ART = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'art')

SKIN = [rgb(2, 1, 0), rgb(3, 1, 0), rgb(5, 3, 1), rgb(6, 4, 2), rgb(7, 5, 2)]
HAIR = [rgb(1, 0, 0), rgb(2, 1, 0)]
GUN = [rgb(0, 0, 0), rgb(1, 1, 1), rgb(3, 3, 2), rgb(5, 5, 3)]


def group(cloth, deep=rgb(0, 0, 0), extra=()):
    """0 deep, 1 dark, 2 shade, 4 middle, 5 light of the cloth; 6 to 10 skin; 11, 12 hair; 13 to 15 more"""
    g = [deep, cloth[0], cloth[1], 0, cloth[2], cloth[3]] + SKIN + HAIR + list(extra)
    return g + [0] * (16 - len(g))


STEEL = (rgb(1, 1, 1), rgb(2, 3, 2), rgb(4, 5, 3), rgb(6, 7, 3))
GROUPS = {
    3: group(STEEL, rgb(0, 0, 1), (rgb(0, 0, 0), rgb(3, 3, 1), rgb(5, 5, 2))),
    4: group((rgb(1, 1, 1), rgb(2, 2, 1), rgb(5, 5, 2), rgb(7, 7, 3)), rgb(0, 0, 1), (rgb(0, 1, 1), rgb(0, 1, 2), rgb(1, 2, 2))),
    5: group((rgb(2, 2, 2), rgb(4, 4, 3), rgb(6, 6, 3), rgb(7, 7, 3)), extra=GUN[1:]),
    6: group((rgb(2, 0, 0), rgb(4, 0, 0), rgb(6, 1, 0), rgb(7, 3, 1)), extra=GUN[1:]),
    7: group((rgb(2, 1, 0), rgb(5, 3, 0), rgb(7, 5, 0), rgb(7, 7, 1)), extra=GUN[1:]),
    8: group((rgb(0, 1, 0), rgb(0, 3, 1), rgb(1, 5, 1), rgb(3, 7, 2)), extra=GUN[1:]),
    9: group((rgb(1, 1, 1), rgb(3, 2, 1), rgb(5, 4, 2), rgb(7, 6, 3)), extra=GUN[1:]),
    10: group((rgb(0, 1, 0), rgb(1, 2, 0), rgb(2, 4, 0), rgb(4, 5, 1)), extra=GUN[1:]),
    11: group((rgb(2, 0, 1), rgb(4, 1, 2), rgb(6, 2, 2), rgb(7, 5, 3)), extra=GUN[1:]),
    12: group((rgb(1, 1, 0), rgb(3, 2, 1), rgb(5, 4, 1), rgb(7, 6, 2)), extra=(rgb(2, 0, 0), rgb(5, 0, 0), rgb(7, 2, 0))),
    13: group((rgb(1, 1, 1), rgb(3, 3, 2), rgb(5, 5, 3), rgb(7, 7, 3)), extra=(rgb(3, 0, 0), rgb(6, 0, 0), rgb(7, 3, 0))),
    14: [rgb(0, 0, 0), rgb(7, 7, 3), rgb(6, 0, 0), 0, rgb(0, 6, 1), rgb(0, 2, 3), rgb(7, 6, 0), rgb(0, 6, 3), rgb(6, 1, 3),
         rgb(7, 4, 0), rgb(3, 3, 2), rgb(5, 5, 3), rgb(3, 0, 0), rgb(0, 3, 0), rgb(0, 1, 2), rgb(4, 3, 0)],
    15: [rgb(1, 0, 0), rgb(3, 0, 0), rgb(6, 1, 0), 0, rgb(7, 3, 0), rgb(7, 5, 0), rgb(7, 7, 1), rgb(7, 7, 3), rgb(1, 1, 1),
         rgb(2, 2, 1), rgb(3, 3, 2), rgb(5, 5, 2), 0, 0, 0, 0],
}
CLOTH = (0, 1, 2, 4, 5, 1)              # the ramp of shade() as numbers of a group
FLESH = (6, 7, 8, 9, 10, 7)
HEAD = (11, 12, 8, 9, 10, 12)
METAL = (0, 13, 14, 15, 15, 13)

BODIES = {0x5C: 5, 0x60: 6, 0x64: 7, 0x6C: 8, 0x70: 9}
#          head rows, the first column of the gun hand, the first column of the gun
HANDS = {0x5C: (8, 17, 22), 0x60: (8, 13, 15), 0x64: (8, 12, 14), 0x6C: (9, 13, 15), 0x70: (6, 12, 14)}
ITEMS = {0x94: (6, 9, 15), 0x98: (1, 2, 12), 0x9C: (1, 5, 14), 0xA0: (1, 4, 13), 0xA4: (1, 8, 14), 0xA8: (7, 5, 14),
         0xAC: (1, 2, 12), 0xB0: (1, 9, 12), 0xB4: (1, 11, 14), 0xB8: (7, 5, 14), 0xBC: (6, 5, 14)}


def ramp(m, p, x, y):
    return shade(p, x, y, m)


def paint(code, p):
    h, w = len(p), len(p[0])
    base = code & 0xFC if code >= 0x18 else code
    shift = 2 * (code & 3) if code >= 0x18 and code < 0xC0 else 0
    out = [[CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if p[y][x] == 2:
                continue
            v, m = p[y][x], CLOTH
            if code < 0x18:                     # RoboCop: steel, black joints, a grey gun
                g = 3
                if code in (0x08, 0x0C, 0x12, 0x13) and x >= 19 or code == 0x0B and x >= 18 and y < 14 or code == 0x15 and x >= 17 and y < 14:
                    m = (13, 1, 14, 15, 15, 13)
                elif code in (0x08, 0x0B, 0x0C, 0x12, 0x13, 0x0E, 0x10, 0x14) and y < 7 and not v:
                    m = (13, 13, 2, 4, 5, 13)
            elif base < 0x28:
                g, m = 12, (0, 1, 2, 4, 5, 13)
                if y < 3 and v:
                    m = (0, 13, 13, 14, 15, 13)
            elif base < 0x38:
                g = 12
            elif base < 0x48:                   # trousers, shoes
                g, m = 4, ((13, 14, 9, 10, 10, 14) if y < h - 3 else (0, 1, 2, 4, 5, 1))
            elif base < 0x58 or 0x7C <= base < 0x84:
                g, m = 11, (HEAD if y < 5 and base < 0x58 else CLOTH)
            elif base == 0x58:
                g, m = 15, (4, 4, 6, 7, 7, 4)
            elif base in BODIES:
                g = BODIES[base]
                rows, hand, gun = HANDS[base]
                m = HEAD if y < rows and x - shift < hand + 2 else METAL if x - shift >= gun else FLESH if x - shift >= hand else CLOTH
            elif base in (0x68, 0x78) or code in (0x69, 0x6A, 0x79, 0x7A):
                g = 5
                m = HEAD if y < 7 and code in (0x68, 0x6A) else CLOTH
                if not v and y > 10:
                    m = (0, 13, 2, 4, 5, 13)
            elif base == 0x74:
                g, m = 10, (METAL if y < 6 and x - shift > 11 else HEAD if y < 11 and 1 < x - shift < 12 else CLOTH)
            elif base == 0x84:
                g, m = 13, (0, 13, 2, 4, 5, 13)
            elif base < 0x94 or 0xC0 <= code < 0xC4:
                g, m = 13, (13, 13, 14, 15, 5, 14)
            elif base < 0xC0:
                g = 14
                light, colour, dark = ITEMS[base]
                m = (dark, colour, light, light, 1, colour)
            else:
                g = 15
                m = {0xC4: (0, 1, 2, 4, 5, 2), 0xC5: (2, 4, 6, 7, 7, 4), 0xC6: (8, 9, 10, 11, 11, 9)}[code]
            n = ramp(m, p, x, y)
            out[y][x] = 16 * g + n
    return out


def palette():
    pal = [0] * 768
    for g, colours in GROUPS.items():
        for n, c in enumerate(colours):
            b = c & 3
            pal[3 * (16 * g + n):3 * (16 * g + n) + 3] = [(c >> 5) * 255 // 7, (c >> 2 & 7) * 255 // 7, (b << 1 | (b >> 1 | b & 1)) * 255 // 7]
    pal[3 * CLEAR:3 * CLEAR + 3] = [255, 0, 255]
    return pal


def moving(name, p):
    """the hook and the mine of stage 3"""
    m, g = {'hook': ((0, 1, 2, 4, 5, 2), 13), 'mine': ((0, 13, 14, 15, 5, 14), 13), 'burst': ((2, 4, 6, 7, 7, 4), 15)}[name]
    return [[CLEAR if v == 2 else 16 * g + shade(p, x, y, m) for x, v in enumerate(row)] for y, row in enumerate(p)]


def main():
    pal = palette()
    only = sys.argv[1:]
    for path in sorted(glob.glob(os.path.join(ART, 'gunmen', '*.png')) + glob.glob(os.path.join(ART, 'men', '*.png'))):
        name = os.path.basename(path)[:-4]
        if only and name not in only:
            continue
        px = moving(name, load(path)) if name in ('hook', 'mine', 'burst') else paint(int(name[1:3], 16), load(path))
        im = Image.new('P', (len(px[0]), len(px)))
        im.putpalette(pal)
        im.putdata([v for row in px for v in row])
        im.save(path)


main()
