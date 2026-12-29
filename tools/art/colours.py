"""The palettes. A colour is (red, green, blue) in the Next's levels, 0 to 7.

PLAY is that of Layer 2 in the whole game. SPRITES has 4 slices of 16, and
index 3 of each slice is transparent.
"""

def ramp(*stops, n=8):
    """n colours from the first stop to the last one, through the others."""
    out = []
    for i in range(n):
        p = i * (len(stops) - 1) / (n - 1)
        k = min(int(p), len(stops) - 2)
        out.append(tuple(int(a + (b - a) * (p - k) + .5) for a, b in zip(stops[k], stops[k + 1])))
    return out

PLAY = [(0, 0, 0)] * 256
def at(first, colours):
    PLAY[first:first + len(colours)] = colours
    return list(range(first, first + len(colours)))

SKY = at(8, [(0, 1, 5), (0, 2, 6), (1, 3, 6), (1, 3, 7), (2, 4, 7), (3, 5, 7), (5, 6, 7), (6, 7, 7)])
CLOUD = at(16, ramp((3, 4, 6), (5, 6, 7), (7, 7, 7)))
PEAK = at(24, ramp((1, 0, 3), (3, 2, 5), (5, 4, 6), (6, 5, 6)))
RIDGE = at(32, ramp((2, 0, 1), (4, 1, 0), (6, 3, 1), (7, 5, 2)))
SAND = at(40, ramp((3, 1, 0), (5, 3, 1), (7, 5, 2), (7, 6, 3)))
ROCK = at(48, ramp((1, 0, 1), (3, 1, 1), (5, 2, 1), (6, 4, 2)))
GREEN = at(56, ramp((0, 1, 0), (0, 3, 1), (2, 5, 1), (5, 7, 2)))
TAR = at(64, ramp((0, 0, 1), (1, 1, 2), (2, 2, 3), (4, 4, 5)))
WOOD = at(72, ramp((1, 0, 0), (3, 1, 0), (5, 3, 1), (7, 5, 3)))
PAPER = at(80, ramp((2, 1, 1), (4, 3, 2), (6, 6, 5), (7, 7, 7)))
DEEP = at(88, ramp((0, 0, 1), (1, 0, 3), (3, 1, 3), (5, 2, 3)))
GOLD = at(96, ramp((2, 1, 0), (5, 3, 0), (7, 6, 0), (7, 7, 4)))
BLUE = at(104, ramp((0, 0, 2), (0, 1, 4), (1, 3, 7), (4, 6, 7)))
FUR = at(112, ramp((1, 0, 0), (3, 1, 0), (4, 2, 1), (6, 4, 2)))
CREAM = at(120, ramp((4, 3, 1), (6, 5, 3), (7, 7, 5)))
STEEL = at(128, ramp((0, 0, 1), (2, 2, 3), (4, 4, 5), (7, 7, 7)))
RED = at(136, ramp((2, 0, 0), (4, 0, 0), (7, 1, 0), (7, 5, 2)))
GREY = at(144, ramp((0, 0, 0), (2, 2, 2), (5, 5, 5), (7, 7, 7)))
PLAY[227] = (7, 0, 7)

K, X = (0, 0, 0), (7, 0, 7)
SPRITES = [
    # the Road Runner: 1-7 blue to white, 8-11 orange and yellow, 12 red, 13-15 dust
    [(0, 0, 1), (0, 0, 3), (0, 1, 5), X, (1, 3, 7), (3, 5, 7), (5, 6, 7), (7, 7, 7), (5, 2, 0), (7, 4, 0), (7, 6, 0), (7, 7, 3), (7, 1, 1), (3, 2, 1), (5, 4, 2), (7, 6, 4)],
    # the Coyote: 1-6 brown to cream, 7 yellow eye, 8 red, 9 orange, 10-14 steel, 15 white
    [(1, 0, 0), (2, 1, 0), (3, 1, 1), X, (4, 2, 1), (5, 3, 2), (7, 5, 3), (7, 7, 2), (6, 0, 0), (7, 3, 0), (1, 1, 2), (2, 2, 4), (3, 4, 5), (5, 6, 6), (6, 7, 7), (7, 7, 7)],
    # warm things: 1-2 brown, 4-6 orange to yellow, 7-9 red, 10-12 sand, 13 green, 14 grey, 15 white
    [(1, 0, 0), (3, 1, 0), (4, 2, 0), X, (6, 3, 0), (7, 5, 0), (7, 7, 1), (3, 0, 0), (6, 0, 0), (7, 3, 2), (5, 3, 1), (6, 5, 3), (7, 7, 5), (1, 5, 1), (4, 4, 4), (7, 7, 7)],
    # cool things: 1-2 blue, 4-6 grey, 7-9 green, 10-12 purple, 13 cyan, 14 yellow, 15 white
    [(0, 0, 1), (0, 1, 4), (1, 3, 6), X, (2, 2, 3), (4, 4, 5), (6, 6, 7), (0, 2, 0), (1, 4, 1), (4, 6, 2), (3, 0, 4), (5, 1, 5), (7, 4, 7), (3, 7, 7), (7, 6, 1), (7, 7, 7)],
]
