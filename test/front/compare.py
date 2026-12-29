#!/usr/bin/env python3
"""compare.py SCREEN SNAPSHOT [LEFT]: a screen of the original (test/front/state.lua) and a snapshot of the
Next (test/next/front.lua). A pixel is the same when both are black or both are not. The new pictures have
other colours, so only the top 128 rows from column LEFT on count. Prints how many differ, and where."""
import sys
from PIL import Image


def original(path):
    s = open(path, 'rb').read()
    out = []
    for y in range(128):
        row = []
        for x in range(256):
            bit = s[(y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 | x >> 3] >> (7 - (x & 7)) & 1
            a = s[6144 + (y >> 3) * 32 + (x >> 3)]
            row.append(bool((a if bit else a >> 3) & 7))
        out.append(row)
    return out


def snapshot(path):
    im = Image.open(path).convert('RGB')
    if im.size != (720, 288):
        sys.exit('%s is not a snapshot of the Next' % path)
    # 256 x 192 begins at line 48. A pixel is two wide and one high.
    left = 96
    return [[max(im.getpixel((left + 2 * x, 48 + y))) > 40 for x in range(256)] for y in range(128)]


if __name__ == '__main__':
    a, b = original(sys.argv[1]), snapshot(sys.argv[2])
    left = int(sys.argv[3]) if len(sys.argv) > 3 else 0
    bad = [(x, y) for y in range(128) for x in range(left, 256) if a[y][x] != b[y][x]]
    print(len(bad), 'differ', (min(x for x, _ in bad), min(y for _, y in bad), max(x for x, _ in bad), max(y for _, y in bad)) if bad else '')
