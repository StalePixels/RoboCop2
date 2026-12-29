"""One line for each basic block of the original's code, from given entries.

    python3 tools/map/blocks.py VIEW OUT LO HI STOP[,STOP..] ENTRY [ENTRY ...]

STOP: addresses that are data, where the trace ends. OUT is a part of the original: keep it in build/.
"""
import sys
from dis import one


def trace(m, lo, hi, stops, entries):
    code, todo, labels = {}, list(entries), {}
    while todo:
        pc = todo.pop()
        while pc not in code and lo <= pc < hi and pc not in stops:
            n, t, to, end, call = one(m, pc)
            code[pc] = n, t, end
            if to is not None:
                labels.setdefault(to, []).append(pc)
                todo.append(to)
            if end:
                break
            pc += n
    return code, labels


if __name__ == '__main__':
    m = open(sys.argv[1], 'rb').read()
    lo, hi = int(sys.argv[3], 16), int(sys.argv[4], 16)
    stops = {int(v, 16) for v in sys.argv[5].split(',') if v}
    ent = [int(v, 16) for v in sys.argv[6:]]
    code, labels = trace(m, lo, hi, stops, ent)
    out, pc, line = [], lo, []
    for a in sorted(code):
        if a != pc or a in labels or not line:
            if line:
                out.append(line)
            if a > pc:
                out.append(['%04x-%04x DATA' % (pc, a - 1)])
            line = ['%04x%s' % (a, '*' if a in labels or a in ent else '')]
        line.append(code[a][1])
        pc = a + code[a][0]
        if code[a][2]:
            out.append(line)
            line = []
    if line:
        out.append(line)
    open(sys.argv[2], 'w').write('\n'.join(l[0] + ' ' + '; '.join(l[1:]) for l in out) + '\n')
    for to in sorted(labels):
        if not lo <= to < hi or to in stops:
            print('%04x from' % to, ' '.join('%04x' % a for a in labels[to][:6]))
    print(len(code), 'instructions')
