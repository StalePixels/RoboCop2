#!/usr/bin/env python3
"""Paints the loading screen: its own colours, with a tone in place of each pattern of dots.

    tools/masks.py png loading --force ; python3 tools/art/loading.py
    tools/masks.py palette loading art/loading/screen.png ; tools/masks.py make loading
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, '..', 'map')]
import orig
from light import load, rgb, save, tones

ATTR = orig.Memory().stream[6144:6912]


def spectrum(c, bright):
    v = 7 if bright else 5
    return (v if c & 2 else 0, v if c & 4 else 0, (3 if bright else 2) if c & 1 else 0)


# text and lettering: the pixels stay as they are
SHARP = [(32, 0, 80, 16), (32, 16, 64, 144), (32, 144, 90, 160), (0, 0, 32, 192), (224, 0, 256, 192)]
HELMET = (68, 0, 206, 82)
BLUE = [rgb(0, 0, 0), rgb(0, 0, 1), rgb(0, 0, 2), rgb(0, 1, 2), rgb(0, 1, 3), rgb(0, 2, 3), rgb(1, 3, 3), rgb(2, 5, 3),
        rgb(4, 6, 3), rgb(6, 7, 3), rgb(7, 7, 3)]
LIGHT = {0: 0.0, 1: 0.40, 5: 0.78, 7: 1.0, 4: 0.6, 2: 0.4, 3: 0.5, 6: 0.9}


def within(x, y, r):
    return r[0] <= x < r[2] and r[1] <= y < r[3]


def helmet(p, t):
    """The light on the helmet, evened out over the edges of the 8 x 8 colour cells."""
    lum = [[0.0] * 256 for _ in range(192)]
    for y in range(192):
        for x in range(256):
            a = ATTR[(y >> 3) * 32 + (x >> 3)]
            k = 1.0 if a & 64 else 0.78
            i, q = LIGHT[a & 7] * k, LIGHT[a >> 3 & 7] * k
            lum[y][x] = q + (i - q) * t[y][x]
    for _ in range(3):
        old = [r[:] for r in lum]
        for y in range(HELMET[1], HELMET[3]):
            for x in range(HELMET[0], HELMET[2]):
                near = [old[yy][xx] for yy in range(max(0, y - 2), y + 3) for xx in range(x - 2, x + 3)
                        if abs(old[yy][xx] - old[y][x]) < 0.16]
                lum[y][x] = sum(near) / len(near)
    return lum


def main():
    path = os.path.join(HERE, '..', '..', 'art', 'loading', 'screen.png')
    p = load(path)
    t = tones(p)
    lum = helmet(p, t)
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            a = ATTR[(y >> 3) * 32 + (x >> 3)]
            if within(x, y, HELMET):
                row.append(BLUE[min(10, int(lum[y][x] * 11))])
                continue
            tone = p[y][x] if any(within(x, y, r) for r in SHARP) else t[y][x]
            ink, paper = spectrum(a & 7, a & 64), spectrum(a >> 3 & 7, a & 64)
            v = rgb(*[int(q + (i - q) * tone + 0.5) for i, q in zip(ink, paper)])
            row.append(v if v != 0xE3 else rgb(6, 0, 3))
        out.append(row)
    save(path, out)


main()
