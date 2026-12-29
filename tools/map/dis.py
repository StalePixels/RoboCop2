"""Follows the code of the original from its entries, and writes a listing.

    python3 tools/map/dis.py MEMORY OUT FIRST LAST ENTRY [ENTRY ...]

FIRST and LAST are the range that has code. MEMORY is 65536 bytes, such as those of memory.py. What the code never reaches
is listed as data. The listing is a part of the original: keep it in build/.
"""
import sys

R = ['b', 'c', 'd', 'e', 'h', 'l', '(hl)', 'a']
RP = ['bc', 'de', 'hl', 'sp']
CC = ['nz', 'z', 'nc', 'c', 'po', 'pe', 'p', 'm']
ALU = ['add', 'adc', 'sub', 'sbc', 'and', 'xor', 'or', 'cp']
ROT = ['rlc', 'rrc', 'rl', 'rr', 'sla', 'sra', 'sll', 'srl']


def one(m, pc):
    """(length, text, jump target or None, ends here, is a call)"""
    at = pc
    b = lambda n: m[(at + n) & 65535]
    op, ix = b(0), None
    pre = 0
    if op in (0xDD, 0xFD):
        ix = 'ix' if op == 0xDD else 'iy'
        pre, at = 1, at + 1
        op = b(0)
    d = lambda: '(%s%+d)' % (ix, (b(1) ^ 128) - 128)
    r = lambda n: R[n] if not ix else (d() if n == 6 else ix + R[n] if n in (4, 5) else R[n])
    rp = lambda n: ix if ix and n == 2 else RP[n]
    w = lambda n: b(n) | b(n + 1) << 8
    x, y, z = op >> 6, op >> 3 & 7, op & 7
    if op == 0xCB:
        if ix:
            o = b(2)
            mem = d()
            return 4, '%s %s' % (ROT[o >> 3 & 7] if o < 64 else ['', 'bit', 'res', 'set'][o >> 6] + ' %d,' % (o >> 3 & 7), mem) \
                + ('' if o & 7 == 6 or 64 <= o < 128 else ',' + R[o & 7]), None, 0, 0
        o = b(1)
        t = ROT[o >> 3 & 7] + ' ' if o < 64 else ['', 'bit', 'res', 'set'][o >> 6] + ' %d,' % (o >> 3 & 7)
        return 2, t + R[o & 7], None, 0, 0
    if op == 0xED:
        o = b(1)
        y, z = o >> 3 & 7, o & 7
        if 0x40 <= o < 0x80:
            if z == 0: return 2, 'in %s,(c)' % R[y], None, 0, 0
            if z == 1: return 2, 'out (c),%s' % R[y], None, 0, 0
            if z == 2: return 2, '%s hl,%s' % ('adc' if y & 1 else 'sbc', RP[y >> 1]), None, 0, 0
            if z == 3:
                return 4, ('ld %s,(%04x)' if y & 1 else 'ld (%s),%s') % ((RP[y >> 1], w(2)) if y & 1 else ('%04x' % w(2), RP[y >> 1])), None, 0, 0
            if z == 4: return 2, 'neg', None, 0, 0
            if z == 5: return 2, 'retn', None, 1, 0
            if z == 6: return 2, 'im %d' % [0, 0, 1, 2][y & 3], None, 0, 0
            return 2, ['ld i,a', 'ld r,a', 'ld a,i', 'ld a,r', 'rrd', 'rld', 'nop', 'nop'][y], None, 0, 0
        if o >= 0xA0 and z < 4 and y >= 4:
            return 2, ['ld', 'cp', 'in', 'ot' if y & 2 else 'out'][z] + ['i', 'd', 'ir', 'dr'][y - 4], None, 0, 0
        return 2, 'db ed,%02x' % o, None, 0, 0
    n = pre + 1
    if x == 0:
        if z == 0:
            if y == 0: return n, 'nop', None, 0, 0
            if y == 1: return n, "ex af,af'", None, 0, 0
            t = (pc + 2 + ((b(1) ^ 128) - 128)) & 65535
            if y == 2: return 2, 'djnz %04x' % t, t, 0, 0
            if y == 3: return 2, 'jr %04x' % t, t, 1, 0
            return 2, 'jr %s,%04x' % (CC[y - 4], t), t, 0, 0
        if z == 1:
            if y & 1: return n, 'add %s,%s' % (rp(2), rp(y >> 1)), None, 0, 0
            return n + 2, 'ld %s,%04x' % (rp(y >> 1), w(1)), None, 0, 0
        if z == 2:
            a = '(%04x)' % w(1)
            t = ['ld (bc),a', 'ld a,(bc)', 'ld (de),a', 'ld a,(de)', 'ld %s,%s' % (a, rp(2)), 'ld %s,%s' % (rp(2), a), 'ld %s,a' % a, 'ld a,%s' % a][y]
            return n + (2 if y > 3 else 0), t, None, 0, 0
        if z == 3: return n, ('dec ' if y & 1 else 'inc ') + rp(y >> 1), None, 0, 0
        e = 1 if ix and y == 6 else 0
        if z == 4: return n + e, 'inc ' + r(y), None, 0, 0
        if z == 5: return n + e, 'dec ' + r(y), None, 0, 0
        if z == 6: return n + 1 + e, 'ld %s,%02x' % (r(y), b(1 + e)), None, 0, 0
        return n, ['rlca', 'rrca', 'rla', 'rra', 'daa', 'cpl', 'scf', 'ccf'][y], None, 0, 0
    if x == 1:
        if op == 0x76: return n, 'halt', None, 0, 0
        if ix and 6 in (y, z):
            return n + 1, 'ld %s,%s' % (d() if y == 6 else R[y], d() if z == 6 else R[z]), None, 0, 0
        return n, 'ld %s,%s' % (r(y), r(z)), None, 0, 0
    if x == 2:
        return n + (1 if ix and z == 6 else 0), ALU[y] + ' ' + r(z), None, 0, 0
    if z == 0: return n, 'ret ' + CC[y], None, 0, 0
    if z == 1:
        if not y & 1: return n, 'pop ' + (['bc', 'de', rp(2), 'af'][y >> 1]), None, 0, 0
        return n, ['ret', 'exx', 'jp (%s)' % rp(2), 'ld sp,' + rp(2)][y >> 1], None, y in (1, 5), 0
    if z == 2: return n + 2, 'jp %s,%04x' % (CC[y], w(1)), w(1), 0, 0
    if z == 3:
        if y == 0: return n + 2, 'jp %04x' % w(1), w(1), 1, 0
        return (n + 1 if y in (2, 3) else n), ['', '', 'out (%02x),a' % b(1), 'in a,(%02x)' % b(1), 'ex (sp),' + rp(2), 'ex de,hl', 'di', 'ei'][y], None, 0, 0
    if z == 4: return n + 2, 'call %s,%04x' % (CC[y], w(1)), w(1), 0, 1
    if z == 5:
        if y & 1: return n + 2, 'call %04x' % w(1), w(1), 0, 1
        return n, 'push ' + ['bc', 'de', rp(2), 'af'][y >> 1], None, 0, 0
    if z == 6: return n + 1, '%s %02x' % (ALU[y], b(1)), None, 0, 0
    return n, 'rst %02x' % (y * 8), y * 8, 0, 1


def follow(m, entries, texts=(), lo=0x5B00, hi=0x10000):
    """{address: (length, text)}, and the set of targets. A call to an address
    in `texts` has a text after it that ends with a 0."""
    code, todo, labels = {}, list(entries), {}
    while todo:
        pc = todo.pop()
        while pc not in code and lo <= pc < hi:
            n, t, to, end, call = one(m, pc)
            code[pc] = n, t
            if to is not None:
                labels.setdefault(to, []).append(pc)
                if lo <= to < hi:
                    todo.append(to)
            if end:
                break
            pc += n
            if call and to in texts:
                while m[pc]:
                    pc += 1
                pc += 1
            pc &= 65535
    return code, labels


def listing(m, code, labels, lo=0x5B00, hi=0x10000):
    out, pc, run = [], lo, None
    owned = set()
    for a, (n, _) in code.items():
        owned.update(range(a, a + n))
    while pc < hi:
        if pc in code:
            n, t = code[pc]
            mark = '\n%04x:' % pc if pc in labels else '     '
            out.append('%s %04x %s' % (mark, pc, t) if pc in labels else '      %04x %s' % (pc, t))
            pc += n
        else:
            end = pc
            while end < hi and end not in code:
                end += 1
            out.append('      %04x-%04x data %s%s' % (pc, end - 1, m[pc:min(end, pc + 24)].hex(' '), ' ...' if end - pc > 24 else ''))
            pc = end
    return '\n'.join(out) + '\n'


if __name__ == '__main__':
    m = open(sys.argv[1], 'rb').read()
    lo, hi, *ent = [int(v, 16) for v in sys.argv[3:]]
    code, labels = follow(m, ent, texts=(0xC895,), lo=lo, hi=hi)
    open(sys.argv[2], 'w').write(listing(m, code, labels, lo, hi))
    print('outside:', ' '.join('%04x' % t for t in sorted(labels) if not lo <= t < hi))
    print(len(code), 'instructions,', sum(n for n, _ in code.values()), 'bytes')
