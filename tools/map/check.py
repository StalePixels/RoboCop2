#!/usr/bin/env python3
"""Decodes every item of map.json, writes the pictures to build/map/items/, and lists the
bytes of the file that are in no item.

    python3 tools/map/check.py
"""
import json
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..')
OUT = os.path.join(ROOT, 'build', 'map', 'items')
DATA = open(os.path.join(ROOT, 'original', 'Robocop 2.dsk'), 'rb').read()
GREY = bytes((0, 0, 0, 255, 255, 255, 0, 90, 160))


def png(name, w, h, px):
    def chunk(t, d):
        return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    rows = b''.join(b'\0' + bytes(px[y * w:y * w + w]) for y in range(h))
    path = os.path.join(OUT, name.replace('/', '-') + '.png')
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 3, 0, 0, 0))
                + chunk(b'PLTE', GREY) + chunk(b'IDAT', zlib.compress(rows)) + chunk(b'IEND', b''))


def bitmap(i, b):
    w, h, masked = i['width_bytes'], i['height'] * i.get('count', 1), i.get('masked')
    if len(b) != w * h * (2 if masked else 1):
        sys.exit('%s: %d bytes for %dx%d' % (i['id'], len(b), w * 8, h))
    px, at = [], 0
    for _ in range(w * h):
        keep, bits = (b[at], b[at + 1]) if masked else (0, b[at])
        at += 2 if masked else 1
        px += [1 if bits >> n & 1 else 2 if keep >> n & 1 else 0 for n in range(7, -1, -1)]
    if i.get('rows') == 'bottom-up':
        px = [p for y in range(h - 1, -1, -1) for p in px[y * w * 8:y * w * 8 + w * 8]]
    if i.get('rows') == 'buffer':
        # the hidden buffer of the game: row y is at (y & 15) * 256 + (y >> 4) * 32
        px = [p for y in range(h) for r in [(y & 15) * 8 + (y >> 4)] for p in px[r * w * 8:r * w * 8 + w * 8]]
    png(i['id'], w * 8, h, px)


def main():
    os.makedirs(OUT, exist_ok=True)
    items = json.load(open(os.path.join(HERE, 'map.json')))
    owner, ids = {}, set()
    for i in items:
        b = b''
        for p in i['pieces']:
            if p['offset'] + p['length'] > len(DATA):
                sys.exit(i['id'] + ' is outside the file')
            b += DATA[p['offset']:p['offset'] + p['length']]
            for o in range(p['offset'], p['offset'] + p['length']):
                if o in owner:
                    sys.exit('%s and %s share byte %d' % (i['id'], owner[o], o))
                owner[o] = i['id']
        if i['id'] in ids:
            sys.exit(i['id'] + ' is there twice')
        ids.add(i['id'])
        if i['kind'] in ('bitmap', 'tiles'):
            bitmap(i, b)
        elif i['kind'] == 'map' and i.get('tiles'):
            bad = [v for v in b if v & 1 or v // 2 >= i['tiles']]
            if bad or len(b) % i['column']:
                sys.exit('%s: %d bytes are no tile, %d bytes over' % (i['id'], len(bad), len(b) % i['column']))
        elif i['kind'] == 'screen' and len(b) != 6912:
            sys.exit(i['id'] + ' is not 6912 bytes')
    print(len(items), 'items,', len(owner), 'of', len(DATA), 'bytes')
    run = None
    for o in range(len(DATA) + 1):
        free = o < len(DATA) and o not in owner
        if free and run is None:
            run = o
        elif not free and run is not None:
            if o - run >= 16:
                print('  no item: %d:%d' % (run, o - run))
            run = None


if __name__ == '__main__':
    main()
