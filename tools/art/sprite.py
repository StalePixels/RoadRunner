"""Paints the sprites.

A sprite of the original has three kinds of pixel: what is behind it, its
lines and its light parts. The light pixels at its edge become a dark outline,
its lines the body, and the light parts inside it the details. SPEC says which
colours, and ZONES where a part of the picture has others.
"""
import colours as C
import own

R, W = 'runner', 'coyote'
CLEAR = own.CLEAR
OUT = 0                                 # the outline, in every slice

# body from dark to light, then the details from dark to light
SPEC = {
    'run': ((2, 4, 5), (5, 6)), 'fast': ((2, 4, 5), (5, 6)), 'peck': ((2, 4, 5), (5, 6)), 'duck': ((2, 4, 5), (5, 6)), 'jump': ((2, 4, 5), (5, 6)),
    'roller': ((2, 4, 5), (6, 6)), 'board': ((2, 4, 5), (6, 6)), 'pot': ((2, 4, 5), (6, 6)), 'rocket': ((2, 4, 5), (6, 6)), 'falls': ((2, 4, 5), (6, 6)),
    'digs': ((1, 2, 10), (11, 12)), 'gopher': ((1, 2, 10), (11, 12)), 'runs': ((1, 2, 10), (11, 12)),
    'snail': ((10, 11, 12), (14, 15)), 'mouse': ((4, 5, 6), (12, 15)), 'bee': ((1, 5, 6), (6, 15)), 'butterfly': ((10, 11, 12), (13, 15)),
    'scorpion': ((7, 8, 9), (5, 6)), 'tortoise': ((7, 8, 9), (9, 14)), 'tnt': ((7, 8, 9), (6, 15)), 'toy': ((2, 4, 10), (12, 15)),
    'bomb': ((1, 4, 5), (6, 15)), 'rolling': ((1, 4, 5), (6, 15)), 'arrow': ((2, 4, 5), (6, 15)), 'weight': ((4, 5, 6), (6, 15)),
    'trap': ((4, 5, 6), (13, 15)), 'bolt': ((5, 6, 6), (15, 15)), 'dart': ((7, 8, 9), (6, 15)), 'hammer': ((1, 2, 4), (10, 12)), 'drill': ((4, 5, 6), (13, 15)),
    'apple': ((7, 8, 9), (9, 15)), 'weed': ((1, 2, 10), (11, 12)), 'bird': ((1, 2, 13), (13, 15)), 'cloud': ((4, 5, 6), (6, 15)),
    'barrel': ((1, 2, 4), (5, 6)), 'saucer': ((4, 5, 6), (13, 15)), 'stilts': ((2, 10, 11), (12, 15)), 'skate': ((1, 2, 13), (14, 15)),
    'seed': ((2, 5, 6), (6, 15)), 'badseed': ((10, 11, 12), (9, 15)), 'burst': ((8, 4, 5), (6, 15)), 'puff': ((10, 11, 12), (12, 15)),
    'icon': ((4, 5, 6), (1, 7)), 'icon2r': ((4, 5, 6), (1, 7)), 'iconjr': ((4, 5, 6), (1, 7)), 'iconpr': ((4, 5, 6), (1, 7)),
    'heartr': ((7, 8, 9), (8, 9)), 'smallr': ((7, 8, 9), (8, 9)), 'appler': ((7, 8, 9), (9, 15)), 'p200': ((6, 6, 15), (7, 7)), 'p400': ((6, 6, 15), (7, 7)),
}
LEGS, BEAK, DUST = ((8, 9, 10), (10, 11)), ((9, 10, 11), (11, 7)), ((13, 14, 15), (15, 15))
IRON, WHEEL, FIRE = ((10, 11, 12), (13, 14)), ((8, 9, 9), (7, 15)), ((8, 9, 7), (7, 15))
# x0, y0, x1, y1, colours. The first one that has the pixel counts. The second
# picture of a pair is 4 pixels to the right: +4 there.
ZONES = {
    'run': [(18, 5, 24, 11, BEAK), (0, 25, 24, 32, LEGS), (0, 21, 3, 25, DUST)],
    'fast': [(18, 5, 24, 11, BEAK), (0, 25, 24, 32, LEGS), (0, 21, 3, 25, DUST)],
    'peck': [(18, 11, 24, 15, LEGS), (0, 22, 7, 32, LEGS), (7, 28, 24, 32, LEGS), (19, 25, 24, 30, BEAK)],
    'duck': [(18, 18, 24, 24, BEAK), (0, 28, 24, 32, LEGS)],
    'jump': [(18, 6, 24, 11, BEAK), (0, 20, 6, 32, LEGS), (13, 23, 24, 32, LEGS)],
    'roller': [(0, 20, 24, 32, IRON)], 'board': [(0, 26, 24, 32, IRON)], 'pot': [(0, 18, 24, 32, IRON)], 'rocket': [(0, 0, 12, 6, FIRE)],
    'bomb': [(0, 0, 16, 4, ((14, 14, 14), (15, 15)))], 'rolling': [(0, 0, 24, 4, ((14, 14, 14), (15, 15)))],
    'saucer': [(0, 7, 24, 9, ((1, 2, 13), (14, 14)))], 'snail': [(12, 3, 24, 16, ((7, 8, 9), (14, 15)))],
    'mouse': [(0, 9, 24, 16, ((10, 11, 12), (12, 15)))], 'bird': [(0, 0, 6, 14, ((4, 5, 6), (6, 15)))],
    'skate': [(0, 11, 24, 14, ((4, 5, 6), (6, 15)))], 'tortoise': [(12, 5, 24, 16, ((8, 9, 9), (14, 15)))],
    'bee': [(9, 0, 18, 7, ((14, 15, 15), (15, 15)))], 'toy': [(0, 19, 24, 24, ((7, 8, 9), (9, 15)))],
    'hammer': [(0, 7, 16, 12, ((14, 14, 15), (15, 15)))], 'stilts': [(0, 18, 7, 23, ((7, 8, 9), (6, 15))), (7, 28, 16, 32, ((7, 8, 9), (6, 15)))],
    'digs': [(0, 0, 16, 10, ((10, 11, 12), (12, 12)))], 'barrel': [(0, 0, 24, 4, ((14, 14, 15), (15, 15)))],
    'apple': [(0, 0, 16, 2, ((13, 13, 13), (13, 13)))], 'appler': [(0, 0, 24, 2, ((13, 13, 13), (13, 13)))],
}
SHIFTED = {'runs', 'snail', 'mouse', 'bee', 'butterfly', 'tortoise', 'bird', 'barrel', 'saucer', 'skate', 'stilts', 'rolling', 'roller', 'board', 'pot', 'rocket', 'appler'}
ICONS = {3: ((7, 8, 9), (8, 9)), 4: ((7, 8, 9), (8, 9)), 5: ((2, 4, 10), (12, 15))}


def split(name):
    base = name.rstrip('0123456789') if name not in ('p200', 'p400', 'tnt') else name
    for k in sorted(SPEC, key=len, reverse=True):
        if name.startswith(k) and name[len(k):].isdigit() | (name == k):
            return k, int(name[len(k):] or 0)
    raise KeyError(name)


def picture(name, rows):
    kind, frame = split(name)
    h, w = len(rows), len(rows[0])
    get = lambda x, y: rows[y][x] if 0 <= x < w and 0 <= y < h else None
    shift = 4 if kind in SHIFTED and frame & 1 or kind == 'jump' and frame else 0
    out = []
    for y in range(h):
        line = []
        for x in range(w):
            v = get(x, y)
            if v is None:
                line.append(CLEAR)
                continue
            body, detail = ICONS.get(frame, SPEC[kind]) if kind == 'icon' else SPEC[kind]
            for x0, y0, x1, y1, colours in ZONES.get(kind, ()):
                if x0 + (shift if x0 else 0) <= x < x1 + shift and y0 <= y < y1:
                    body, detail = colours
                    break
            edge = any(get(x + i, y + j) is None and not (y + j < 0 or y + j >= h or x + i < 0 or x + i >= w)
                       for i, j in ((-1, 0), (1, 0), (0, -1), (0, 1), (-1, -1), (1, 1), (1, -1), (-1, 1)))
            lit = get(x, y - 1) != 1 or get(x - 1, y) != 1
            shade = get(x, y + 1) != 1 or get(x + 1, y) != 1
            if v == 1:
                line.append(body[2] if lit and not shade else body[0] if shade and not lit else body[1])
            elif edge:
                line.append(OUT)
            else:
                line.append(detail[1] if get(x - 1, y) != 1 or get(x, y - 1) != 1 else detail[0])
        out.append(line)
    return out


# the slice of the Coyote, as indexes of Layer 2
TO_PLAY = [C.FUR[0], C.FUR[1], C.FUR[2], 227, C.FUR[4], C.FUR[5], C.CREAM[4], C.GOLD[6], C.RED[4], C.RED[6],
           C.STEEL[1], C.STEEL[2], C.STEEL[4], C.STEEL[5], C.STEEL[6], C.PAPER[7]]

def falling(name, rows):
    if int(name[5:]) >= 7:                          # the cloud where he lands
        light = {CLEAR: 227, OUT: C.ROCK[2]}
        return [[light.get(v, C.CLOUD[min(7, v)]) for v in line] for line in picture('falls' + name[5:], rows)]
    return [[TO_PLAY[v] for v in line] for line in picture(name, rows)]
