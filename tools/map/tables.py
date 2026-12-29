#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json: one region for each bank of the original, and the
pictures in groups that load together. Stops when the map and a region disagree.

    python3 tools/map/tables.py
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import orig

ROOT = os.path.join(HERE, '..', '..')
BASE = {5: 0x4000, 2: 0x8000}
PAGES = {5: 48, 2: 50, 0: 52, 1: 54, 3: 56, 4: 58, 6: 60, 7: 62}
# group: bank, first parts of the ids
GROUPS = [('gunmen', 1), ('men', 4), ('stage0', 0), ('stage36', 6), ('message', 1),
          ('scenes', 7), ('panel', 2)]
FIRST_PAGE = 64


def place_pieces(bank, length):
    out = []
    for o in orig.Memory().at[bank][:length]:
        if out and sum(out[-1]) == o:
            out[-1][1] += 1
        else:
            out.append([o, 1])
    return [{'file': 1, 'offset': o, 'length': n} for o, n in out]


def group_of(i):
    head = i['id'].split('/')[0]
    if head == 'sprites':
        return 'gunmen' if i['bank'] == 1 else 'men'
    if head == 'tiles':
        return 'stage0' if i['bank'] == 0 else 'stage36'
    return {'menu': 'message', 'message': 'message', 'scenes': 'scenes', 'panel': 'panel'}.get(head)


def main():
    items = json.load(open(os.path.join(HERE, 'map.json')))
    length = {b: 0x1200 if b == 0 else 0x4000 for b in PAGES}
    regions = {b: {'name': 'bank%d' % b, 'page': PAGES[b], 'first': '0x%04X' % BASE.get(b, 0xC000),
                   'pieces': place_pieces(b, length[b])} for b in PAGES}
    pictures, size = [], {}
    for i in items:
        g = group_of(i)
        if i['kind'] not in ('bitmap', 'tiles') or g is None:
            continue
        a, n = int(i['address'], 16), sum(p['length'] for p in i['pieces'])
        r = regions[i['bank']]
        flat = [o for p in r['pieces'] for o in range(p['offset'], p['offset'] + p['length'])]
        at = a - int(r['first'], 16)
        want = [o for p in i['pieces'] for o in range(p['offset'], p['offset'] + p['length'])]
        if flat[at:at + n] != want:
            sys.exit(i['id'] + ': the map and the region have other bytes')
        p = {'id': g + '/' + i['id'].split('/')[1], 'region': r['name'], 'address': i['address'],
             'kind': 'font' if 'count' in i else 'bitmap', 'width_bytes': i['width_bytes'], 'height': i['height']}
        if i.get('masked'):
            p['masked'] = True
        if i.get('rows') == 'bottom-up':
            p['rows'] = 'bottom-up'
        p['sets'] = ['men' if g in ('gunmen', 'men') else 'play']
        # tiles: runs of 32, which fill one page
        for run in range(0, i.get('count', 1), 32):
            q = dict(p)
            if 'count' in i:
                q['count'] = min(32, i['count'] - run)
                q['id'] += '_%d' % (run // 32)
                q['address'] = '0x%04X' % (a + run * i['width_bytes'] * i['height'])
            pictures.append(q)
            size.setdefault(g, []).append(q['width_bytes'] * 8 * q['height'] * q.get('count', 1))
    groups, page = [], FIRST_PAGE
    for g, bank in GROUPS:
        used, free = 0, 0                       # no picture crosses a page unless it is over 8K
        for n in size[g]:
            if n > 8192:
                used, free = used + -(-n // 8192), 0
            else:
                if n > free:
                    used, free = used + 1, 8192
                free -= n
        groups.append({'name': g, 'region': 'bank%d' % bank, 'page': page, 'pages': used, 'pictures': [g]})
        page += used
    for b in PAGES:                             # the banks with no pictures load too
        if b not in [k for _, k in GROUPS]:
            groups.append({'name': 'data%d' % b, 'region': 'bank%d' % b, 'page': 64, 'pages': 0, 'pictures': []})
    sets = [{'name': 'play', 'first': 0, 'count': 256}, {'name': 'men', 'first': 48, 'count': 208}]
    with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
        def rows(v):
            return '[\n  ' + ',\n  '.join(json.dumps(x) for x in v) + '\n ]'
        f.write('{\n "regions": %s,\n "groups": %s,\n "sets": %s,\n "pictures": %s,\n "data": []\n}\n'
                % (rows(regions.values()), rows(groups), rows(sets), rows(pictures)))
    for g in groups:
        print(g['name'], 'pages', g['page'], 'to', g['page'] + g['pages'] - 1)


if __name__ == '__main__':
    main()
