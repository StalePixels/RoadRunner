#!/usr/bin/env python3
"""Paints the loading screen, the panel and the two portraits: art/loading and
art/panel. Then run tools/masks.py palette, make and check.

The original has two colours in each cell of 8x8, and mixes them with patterns
of dots. Here a pattern becomes the tone that it stands for, and a line stays a
line. TONES has the ramps, from the paper's side to the ink's.
"""
import os, sys
TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path[:0] = [os.path.join(TOP, 'tools'), os.path.join(TOP, 'tools', 'map'), os.path.join(TOP, 'tools', 'art')]
from PIL import Image
import colours as C
import memory as mem

BASE = [(0, 0, 0), (0, 1, 6), (7, 1, 1), (6, 0, 6), (0, 5, 1), (1, 6, 7), (7, 6, 0), (7, 7, 7)]
DIM = [(0, 0, 0), (1, 2, 6), (4, 0, 1), (4, 0, 4), (0, 3, 1), (0, 4, 5), (7, 5, 1), (5, 5, 6)]


def tone(ink, x, y):
    """How much of the ink is here, 0 to 1. A pattern of dots is even over 4x4."""
    h, w = len(ink), len(ink[0])
    at = lambda i, j: ink[max(0, min(h - 1, j))][max(0, min(w - 1, i))]
    v = at(x, y)
    same = sum(at(x + i, y + j) == v for i, j in ((-1, 0), (1, 0), (0, -1), (0, 1)))
    if same >= 2:
        return v * 1.0
    n = t = 0
    for j in range(-2, 3):
        for i in range(-2, 3):
            k = (3 - abs(i)) * (3 - abs(j))
            n += k * at(x + i, y + j); t += k
    f = n / t
    return f if same == 0 or .3 < f < .7 else .5 * f + .5 * v


def mix(a, b, f):
    return tuple(int(p + (q - p) * f + .5) for p, q in zip(a, b))


def paint(ink, attrs, paint_more=None, crisp=()):
    h, w = len(ink), len(ink[0])
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            a = attrs[y // 8][x // 8]
            table = BASE if a & 64 else DIM
            f = float(ink[y][x]) if any(x0 <= x < x1 and y0 <= y < y1 for x0, y0, x1, y1 in crisp) else tone(ink, x, y)
            c = mix(table[a >> 3 & 7], table[a & 7], f)
            row.append(paint_more(x, y, c, f, a) if paint_more else c)
        out.append(row)
    return out


def near(c):
    best = min((i for i in range(256) if i != 227), key=lambda i: sum((p - q) ** 2 * k for p, q, k in zip(c, C.PLAY[i], (3, 4, 2))))
    return best


def save(pixels, colours, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(pixels[0]), len(pixels)))
    im.putpalette([v * 255 // 7 for c in colours for v in c])
    im.putdata([v for r in pixels for v in r])
    im.save(path)


def ball(x, y, cx, cy, r):
    """Light on something round, from the top left: -1 to 1."""
    return max(-1.0, min(1.0, -((x - cx) + (y - cy)) / (1.4 * r)))


def loading(m):
    ink = [[m[0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3] >> (7 - x % 8) & 1 for x in range(256)] for y in range(192)]
    attrs = [[m[0x5800 + r * 32 + c] for c in range(32)] for r in range(24)]
    def more(x, y, c, f, a):
        r, g, b = c
        if (a & 7 == 4 or a >> 3 & 7 == 4) and g > r:   # the rings: warm at the centre, and red outside
            far = max(0.0, min(1.0, (((x - 128) ** 2 + (y - 96) ** 2) ** .5 - 40) / 100))
            return mix((0, 0, 1), mix((7, 6, 1), (6, 1, 0), far), g / 5)
        if b > 4 and r < 2 and g < 3:                   # his feathers
            return mix((0, 1, 4), (3, 5, 7), .5 + .5 * ball(x, y, 136, 58, 40))
        if r > 4 and g > 3 and b < 3 and 90 < y < 125:   # his beak
            return mix((6, 3, 0), (7, 7, 1), .55 + .45 * ball(x, y, 126, 104, 18))
        if r > 4 and g > 3 and b < 3 and 150 < y < 168:  # the title
            return mix((7, 7, 2), (7, 2, 0), (y - 151) / 16)
        return c
    px = paint(ink, attrs, more, ((176, 28, 256, 38), (0, 174, 256, 185), (14, 44, 60, 58)))
    seen = sorted({c for r in px for c in r})
    assert len(seen) < 255, len(seen)
    index, table = {}, [(0, 0, 0)] * 256
    n = 0
    for c in seen:
        if n == 227: n += 1
        index[c], table[n] = n, c
        n += 1
    table[227] = (7, 0, 7)
    save([[index[c] for c in r] for r in px], table, os.path.join(TOP, 'art', 'loading', 'screen.png'))


def block(m, name, a, columns):
    ink = [[m[a + y * columns + x // 8] >> (7 - x % 8) & 1 for x in range(columns * 8)] for y in range(48)]
    at = a + columns * 48
    attrs = [[m[at + r * columns + c] for c in range(columns)] for r in range(6)]
    def more(x, y, c, f, a):
        if name == 'runner':
            if a & 7 == 1 or a >> 3 & 7 == 1:
                return mix(c, (3, 5, 7), .45 * max(0, ball(x, y, 30, 16, 24)) * (c[2] > 3))
            if c[0] > 5 and c[1] < 3 and x < 26:         # the sun and its sky
                return mix((7, 5, 0), (6, 1, 0), min(1, ((x - 11) ** 2 + (y - 20) ** 2) ** .5 / 14))
        if name == 'coyote' and c[0] > 4 and c[1] > 3 and c[2] < 3:
            return mix((3, 1, 0), (7, 5, 3), .5 + .5 * ball(x, y, 32, 22, 26))
        if name == 'middle':
            if x < 72 and c[0] > 4 and c[1] > 3 and c[2] < 3:
                return mix((7, 7, 2), (6, 2, 0), y / 47)
            if x < 72 and c[0] == c[1] and c[0] > 2:
                return mix((7, 7, 7), (3, 3, 4), y / 47)
        return c
    px = paint(ink, attrs, more, ((0, 8, 20, 14), (78, 16, 128, 32), (0, 24, 20, 32)) if name == 'middle' else ())
    if name == 'middle':                                 # the boxes of the numbers: the tilemap writes in them
        for x0, y0, x1, y1 in ((23, 7, 73, 17), (23, 23, 73, 33), (86, 23, 128, 33)):
            for y in range(y0, y1):
                for x in range(x0, x1):
                    px[y][x] = (0, 0, 1) if x0 < x < x1 - 1 and y0 < y < y1 - 1 else (0, 0, 0)
    memo = {}
    for r in px:
        for c in r:
            if c not in memo: memo[c] = near(c)
    save([[memo[c] for c in r] for r in px], C.PLAY, os.path.join(TOP, 'art', 'panel', name + '.png'))


if __name__ == '__main__':
    m = mem.memory()
    loading(m)
    for name, a, columns in (('runner', 0xBD19, 7), ('coyote', 0xBE93, 8), ('middle', 0xC043, 17)):
        block(m, name, a, columns)
