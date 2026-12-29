#!/usr/bin/env python3
"""Writes tools/map/map.json: every known thing in the original, with its place in the file.

    python3 tools/map/items.py
"""
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import orig

M = orig.Memory()
ITEMS = []


def pieces(bank, off, length):
    out = []
    for o in M.at[bank][off:off + length]:
        if o is None:
            sys.exit('bank %d + %04x is not in the file' % (bank, off))
        if out and out[-1]['offset'] + out[-1]['length'] == o:
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': o, 'length': 1})
    return out


def item(name, kind, bank, address, length, **more):
    """address: where the loader puts it. more['runs_at']: where the game moves it."""
    ITEMS.append(dict({'id': name, 'kind': kind, 'bank': bank, 'address': '0x%04X' % address,
                       'pieces': pieces(bank, address & 0x3FFF, length)}, **more))


def sprites():
    seen = {}
    b = M.bank[4]
    for c in range(0xC7):
        p, h, w = b[4 * c] | b[4 * c + 1] << 8, b[4 * c + 2], b[4 * c + 3]
        if c in (0x6B, 0x7B):
            continue
        bank = 1 if c < 0x38 else 4
        if (bank, p) in seen:                   # C0 to C3 are one picture
            seen[bank, p]['codes'].append(c)
            continue
        item('sprites/s%02x' % c, 'bitmap', bank, p, 2 * (w & 127) * h, width_bytes=w & 127, height=h,
             masked=True, rows='bottom-up', codes=[c], faces='left' if w & 128 else 'right')
        seen[bank, p] = ITEMS[-1]


def moving():
    """what hangs and falls in stage 3: only the first of the 4 copies that are moved to the right"""
    for name, at, w, h in (('hook', 0xF5E9, 2, 32), ('mine', 0xF409, 2, 10), ('burst', 0xF4A9, 4, 10)):
        item('sprites/' + name, 'bitmap', 1, at, 2 * w * h, width_bytes=w, height=h, masked=True, rows='bottom-up', codes=[])


def build():
    item('loading/screen', 'screen', 5, 0x4000, 6912)
    item('code/start', 'code', 2, 0x8800, 0x2F)
    item('tables/sprites', 'table', 4, 0xC000, 4 * 0xC7, used_by='AAC3')
    sprites()
    moving()
    for n, (bank, at) in enumerate(((0, 0xC000), (6, 0xC000), (6, 0xCA00))):
        item('tiles/stage%d' % (3 * n), 'tiles', bank, at, 80 * 32, width_bytes=2, height=16, count=80)
    t = M.bank[6][0x1400:0x140C]
    for n, column in enumerate((32, 48, 64)):
        src, length = t[4 * n] | t[4 * n + 1] << 8, t[4 * n + 2] | t[4 * n + 3] << 8
        item('maps/stage%d' % (3 * n), 'map', 6, src, length, column=column, tiles=80)
    item('tables/maps', 'table', 6, 0xD400, 12)
    item('message/face', 'bitmap', 1, 0xF7E9, 512, width_bytes=8, height=64)
    item('message/face_colours', 'colours', 1, 0xF9E9, 64, width=8)
    item('message/badge', 'bitmap', 1, 0xFA29, 960, width_bytes=15, height=64)
    item('message/badge_colours', 'colours', 1, 0xFDE9, 120, width=15)
    item('menu/heading', 'bitmap', 1, 0xF289, 384, width_bytes=16, height=24)
    item('range/map', 'map', 3, 0xE7E4, 128, column=0, tiles=0)
    top = max(M.bank[3][0x27E4:0x2864]) + 1
    item('range/tiles', 'tiles', 3, 0xDFC4, 32 * top, width_bytes=2, height=16, count=top)
    item('range/colours', 'colours', 3, 0xFD4B, 512, width=32)
    item('range/order', 'table', 3, 0xF2AC, 208)
    item('range/pictures', 'table', 3, 0xF254, 88)
    b = M.bank[3]
    for k in range(22):
        p, h, w = b[0x3254 + 4 * k] | b[0x3255 + 4 * k] << 8, b[0x3256 + 4 * k], b[0x3257 + 4 * k]
        masked = k >= 16
        item('range/t%02d' % k, 'bitmap', 3, p, (2 if masked else 1) * w * h, width_bytes=w, height=h,
             masked=masked, rows='bottom-up')
    for r in range(8):
        p = b[0xE7C + 2 * r] | b[0xE7D + 2 * r] << 8
        item('puzzle/round%d' % r, 'field', 3, p, 88)
    item('puzzle/rounds', 'table', 3, 0xCE7C, 32)
    item('sound/player', 'code', 7, 0xC000, 0x5A)
    item('sound/tunes', 'table', 7, 0xC976, 35)
    item('sound/notes', 'table', 7, 0xC495, 192)
    item('sound/effects', 'table', 7, 0xC814, 32)
    s = M.bank[7]
    for n in range(16):
        p = s[0x814 + 2 * n] | s[0x815 + 2 * n] << 8
        item('sound/effect%x' % n, 'effect', 7, p, 17)
    for name, at, n in (('spawns0', 0x7185, 0x58), ('spawns3', 0x7395, 0x12), ('spawns6', 0x7401, 2)):
        item('play/' + name, 'table', 5, at, 6 * n)
    item('play/lifts', 'table', 5, 0x78E0, 52)
    item('play/mines', 'table', 5, 0x7914, 273)
    # moved from CA00 to F780 at the start
    for name, at, length in (('stage0', 0xFB75, 37), ('stage3', 0xFB9A, 37), ('stage6', 0xFBBF, 37),
                             ('jump', 0xFC2A, 42), ('types', 0xFCB3, 187), ('shots', 0xFD82, 168)):
        item('play/' + name, 'table', 0, at - 0xF780 + 0xCA00, length, runs_at='0x%04X' % at)

    item('panel/panel', 'bitmap', 2, 0x8000, 2048, width_bytes=32, height=64)
    for name, at in (('over', 0xD000), ('start', 0xE000), ('lost', 0xF000)):
        item('scenes/' + name, 'bitmap', 7, at, 4096, width_bytes=32, height=128, rows='buffer')
    # code, texts and variables between the items above: (bank, first, last, name, kind)
    for bank, first, last, name, kind in REST:
        item(name, kind, bank, first, last - first + 1)
    track_headers()


# What the tables above do not name. "mixed" is code with its variables and small tables.
REST = [
    (5, 0x5B00, 0x7184, 'code/menu', 'mixed'), (5, 0x740D, 0x78DF, 'code/enemies', 'mixed'),
    (5, 0x7A25, 0x7FFF, 'code/boss', 'mixed'),
    (2, 0x882F, 0xBFFF, 'code/platform', 'mixed'),
    (0, 0xCA00, 0xCDF4, 'code/moved_low', 'mixed'), (0, 0xCE64, 0xCEA9, 'tables/tile_changes', 'mixed'),
    (0, 0xCED4, 0xCF32, 'tables/movements', 'mixed'), (0, 0xCFEE, 0xCFFF, 'code/gate', 'mixed'),
    (0, 0xD0AA, 0xD1FF, 'code/moved_high', 'mixed'),
    (3, 0xCE9C, 0xDFC3, 'code/puzzle', 'mixed'), (3, 0xF37C, 0xF510, 'tables/aim', 'mixed'),
    (3, 0xFF4B, 0xFFFF, 'unknown/b3_end', 'unknown'),
    (7, 0xC05A, 0xC494, 'code/sound', 'mixed'), (7, 0xC555, 0xC813, 'code/sound2', 'mixed'),
    (7, 0xC944, 0xC975, 'code/sound3', 'mixed'), (7, 0xC999, 0xCFFF, 'sound/music', 'music'),
]


def track_headers():
    """the header of the disk, track 0 with the loader, and the header of each track"""
    for name, kind, offset, length in [('disk/header', 'header', 0, 256), ('disk/track0', 'loader', 256, 4864)] \
            + [('disk/track%d' % t, 'header', 5120 + (t - 1) * 6400, 256) for t in range(1, 21)] \
            + [('disk/other_games', 'unused', 133120, len(M.disk) - 133120)]:
        ITEMS.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}]})


if __name__ == '__main__':
    build()
    with open(os.path.join(orig.HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')
