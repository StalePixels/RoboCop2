"""How the painters colour the original's pixels. A material is a ramp of 6 colours, RRRGGGBB:
deep, dark, and then shade, middle and light, and last the one for single dots.
The light comes from the top left."""
from PIL import Image

CLEAR = 0xE3


def rgb(r, g, b):
    """0 to 7, 0 to 7, 0 to 3"""
    return r << 5 | g << 2 | b


def load(path):
    im = Image.open(path)
    if set(im.getdata()) - {0, 255, CLEAR}:
        raise SystemExit(path + ' is a finished picture: delete its mask, then masks.py png --force')
    return [[{0: 0, 255: 1, CLEAR: 2}[im.getpixel((x, y))] for x in range(im.width)] for y in range(im.height)]


def save(path, px):
    """8-bit palette PNG where an index is its own colour"""
    im = Image.new('P', (len(px[0]), len(px)))
    pal = []
    for i in range(256):
        b = i & 3
        pal += [(i >> 5) * 255 // 7, (i >> 2 & 7) * 255 // 7, (b << 1 | (b >> 1 | b & 1)) * 255 // 7]
    im.putpalette(pal)
    im.putdata([v for row in px for v in row])
    im.save(path)


def around(p, x, y, v, wrap):
    """how many of the 8 neighbours have the value v. Outside: as the edge, or the other side"""
    h, w, n = len(p), len(p[0]), 0
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if dx or dy:
                xx, yy = x + dx, y + dy
                if wrap:
                    xx, yy = xx % w, yy % h
                else:
                    xx, yy = min(max(xx, 0), w - 1), min(max(yy, 0), h - 1)
                n += p[yy][xx] == v
    return n


def at(p, x, y):
    return p[min(max(y, 0), len(p) - 1)][min(max(x, 0), len(p[0]) - 1)]


def shade(p, x, y, m):
    """the colour of a pixel in the material m"""
    if p[y][x] == 2:
        return CLEAR
    if p[y][x]:
        up, left, down, right = at(p, x, y - 1), at(p, x - 1, y), at(p, x, y + 1), at(p, x + 1, y)
        if up != 1 or left != 1:
            return m[4]
        if down != 1 or right != 1:
            return m[2]
        return m[3]
    n = around(p, x, y, 0, False)
    return m[0] if n == 8 else m[5] if n <= 1 else m[1]


def tones(p):
    """0.0 to 1.0 for each pixel. Where the original has a pattern of dots, the tone that it
    stands for; a line or an edge stays as it is."""
    h, w = len(p), len(p[0])
    out = [[0.0] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            near = [at(p, x + dx, y + dy) for dy in (-1, 0, 1) for dx in (-1, 0, 1)]
            wide = [at(p, x + dx, y + dy) for dy in (-2, -1, 0, 1, 2) for dx in (-2, -1, 0, 1, 2)]
            # changes from pixel to pixel along the rows and columns: many in a pattern of dots
            flips = sum(at(p, x + dx, y + dy) != at(p, x + dx + 1, y + dy) for dy in (-1, 0, 1) for dx in (-2, -1, 0, 1)) \
                + sum(at(p, x + dx, y + dy) != at(p, x + dx, y + dy + 1) for dx in (-1, 0, 1) for dy in (-2, -1, 0, 1))
            alone = sum(v == p[y][x] for v in near) <= 2        # itself, and one more at most
            if flips >= 11 or alone:
                out[y][x] = sum(wide) / 25
            elif flips >= 7:
                out[y][x] = (sum(near) / 9 + p[y][x]) / 2
            else:
                out[y][x] = float(p[y][x])
    return out


def pick(t, m):
    """the colour of a tone in a ramp from dark to light"""
    return m[min(len(m) - 1, int(t * len(m)))]
