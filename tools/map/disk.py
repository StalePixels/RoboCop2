#!/usr/bin/env python3
"""Lists the tracks and sectors of the original disk, with their file offsets."""
import sys


def tracks(d):
    """[(track, [(id, size code, file offset, stored size, st1, st2)])]"""
    if d[:8] != b'EXTENDED':
        sys.exit('not an extended DSK')
    out, at = [], 256
    for i, s in enumerate(d[0x34:0x34 + d[0x30] * d[0x31]]):
        if not s:
            continue
        head, p, secs = d[at:at + 256], at + 256, []
        for k in range(head[21]):
            e = head[24 + 8 * k:32 + 8 * k]
            size = e[6] + 256 * e[7]
            secs.append((e[2], e[3], p, size, e[4], e[5]))
            p += size
        out.append((i, secs))
        at += s * 256
    return out


if __name__ == '__main__':
    data = open(sys.argv[1], 'rb').read()
    for t, secs in tracks(data):
        print(t, ' '.join(f'{i:02x}/{n}:{size}@{p}' + (f'!{a:02x}{b:02x}' if a or b else '')
                          for i, n, p, size, a, b in secs))
