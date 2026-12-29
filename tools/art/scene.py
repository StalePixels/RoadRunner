"""Paints the scenes: the two rooms, the two runs, the gorge and the fall.

The original's pixels give the place of every rock, bush and plank, and how
dense its lines are there gives the light. The colours, the sky, the depth and
the light come from here.
"""
import colours as C

CLOUDS, SPOTS = {26, 27, 28, 29}, {59, 60, 30}
RIDGE = {4, 5, 6, 7, 9, 10, 11, 12, 57, 58, 67, 68, 69}
BLUFFS = {67, 68, 69}
PEAKS = {65, 66}
ROCK = {24, 25, 35, 36, 46, 47, 51, 53, 55}
LEDGE = {52}
ROAD = {1, 3, 61, 62, 63}
BUSH = {20, 21, 22, 31, 33, 34, 48, 49, 50, 64}
CACTUS = {17, 18, 19}
SEED = {13, 14, 15, 16}
SIGN = {41, 42, 43, 44}
CAVE = {37, 38}
FENCE, BRIDGE, GAP = 54, 45, 39


def pick(ramp, v):
    return ramp[max(0, min(len(ramp) - 1, int(v + .5)))]


class Scene:
    def __init__(self, tiles, ink, wraps):
        self.t, self.ink, self.h, self.wraps = tiles, ink, len(ink), wraps
        # a run repeats after 31 columns. Its last column is the first one again
        self.w = len(ink[0]) - 16 if wraps else len(ink[0])
        self.clouds = None
        self.contour = self.find_contour()

    def on(self, x, y):
        if self.wraps:
            x %= self.w
        x, y = max(0, min(self.w - 1, x)), max(0, min(self.h - 1, y))
        return self.ink[y][x] == 1

    def tile(self, x, y):
        if self.wraps:
            x %= self.w
        x, y = max(0, min(self.w - 1, x)), max(0, min(self.h - 1, y))
        return self.t[y // 16][x // 16]

    def density(self, x, y):
        """0 to 1: the lines at this pixel and round it."""
        n = 3 * self.on(x, y)
        for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            n += 1.25 * self.on(x + dx, y + dy)
        for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1)):
            n += .75 * self.on(x + dx, y + dy)
        return n / 11

    def light(self, x, y):
        """1 on a side that faces the light, from the top left, and -1 on the other."""
        return (self.on(x + 1, y + 1) or self.on(x, y + 1)) - (self.on(x - 1, y - 1) or self.on(x, y - 1))

    def find_contour(self):
        """The first row of the ground in each column."""
        top = []
        for x in range(self.w):
            for y in range(self.h):
                n = self.tile(x, y)
                if n in CLOUDS or n in PEAKS or n == 0:
                    continue
                if n in RIDGE and not self.on(x, y) and y % 16 < 12:
                    continue
                break
            top.append(y)
        # a gap between two bushes is not a hole
        out = []
        for x in range(self.w):
            near = [top[(x + d) % self.w] if self.wraps else top[max(0, min(self.w - 1, x + d))] for d in range(-2, 3)]
            out.append(sorted(near)[1])
        return out

    # --- one pixel ---------------------------------------------------------
    def sky(self, x, y):
        n = self.tile(x, y)
        if n in PEAKS or (n == 0 and self.tile(x, y - 16) in PEAKS):
            for up in range(y // 16 * 16, y + 1):
                if self.on(x, up) or self.on(x - 1, up) or self.on(x + 1, up):
                    return pick(C.PEAK, 5.4 - 3.4 * self.density(x, y) + .7 * self.light(x, y))
        if n in CLOUDS and self.cloud(x, y):
            under = not self.cloud(x, y + 2)
            return pick(C.CLOUD, 7 - 3 * under - 1.6 * (not under and not self.cloud(x, y + 4)) - .9 * self.on(x, y))
        return pick(C.SKY, .6 + y / 11)

    def cloud(self, x, y):
        """Inside a cloud: the lines grown by 2 pixels, then shrunk again."""
        if self.clouds is None:
            ink = {(a, b) for b in range(self.h) for a in range(self.w) if self.on(a, b) and self.tile(a, b) in CLOUDS}
            disc = [(i, j) for i in range(-2, 3) for j in range(-2, 3) if abs(i) + abs(j) < 4]
            grown = {((a + i) % self.w if self.wraps else a + i, b + j) for a, b in ink for i, j in disc}
            inside = lambda a, b: ((a % self.w if self.wraps else a), b) in grown or not 0 <= b
            self.clouds = {(a, b) for a, b in grown if all(inside(a + i, b + j) for i, j in disc)}
            # what the sky round a cloud cannot reach is inside it
            open_sky, todo = set(), [(a, b) for b in range(self.h) for a in range(self.w) if self.tile(a, b) not in CLOUDS or b == 0]
            while todo:
                at = todo.pop()
                if at in open_sky or at in self.clouds:
                    continue
                open_sky.add(at)
                for i, j in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                    a, b = at[0] + i, at[1] + j
                    a = a % self.w if self.wraps else a
                    if 0 <= a < self.w and 0 <= b < self.h and self.tile(a, b) in CLOUDS:
                        todo.append((a, b))
            self.clouds |= {(a, b) for b in range(self.h) for a in range(self.w) if self.tile(a, b) in CLOUDS and (a, b) not in open_sky}
        return ((x % self.w if self.wraps else x), y) in self.clouds

    def ground(self, x, y):
        n, d, l, dark = self.tile(x, y), self.density(x, y), self.light(x, y), self.on(x, y)
        depth = (y - 40) / 30                       # near ground is lighter
        sand = lambda k=0: pick(C.SAND, 5 + min(1.6, depth) - 4.2 * d + .5 * l + k)
        if n in RIDGE or n == 40:
            edge = y - self.contour[x] < 2
            if n in BLUFFS:                         # one in front of the ridge has a top of its own
                top = next((v for v in range(y // 16 * 16, y // 16 * 16 + 16) if self.on(x - 1, v) or self.on(x, v) or self.on(x + 1, v)), 999)
                if y < top:
                    return sand() if self.tile(x, y - 16) not in RIDGE else sand(-.6)
                edge = y - top < 2
            under = self.tile(x, y + 16)
            if under not in RIDGE and under not in ROCK and y % 16 > 9 and d < (y % 16 - 9) * .13:
                return sand(-1)                     # its foot goes into the sand
            return pick(C.RIDGE, 5 - 3.8 * d + .8 * l + 1.4 * edge)
        if n in ROCK:
            return pick(C.ROCK, 6 - 5.4 * d + .8 * l)
        if n in LEDGE:
            v = y % 16
            if v < 3:
                return pick(C.SAND, 7 - 2 * d)
            if v < 7:
                return pick(C.SAND, 5.2 - 2.5 * d)
            return pick(C.ROCK, 6.3 - 5 * d - (v == 7) * 3)
        if n in ROAD:
            v = y % 16
            if not dark:                            # the lines on the road, and the rock over it
                if n == 1 or n == 3:
                    return C.PAPER[7] if v > 4 else pick(C.SAND, 5 - 2 * d)
                return pick(C.GOLD, 6) if 5 < v < 12 else pick(C.ROCK, 5.5 - 4 * d)
            return pick(C.TAR, 4.6 - abs(v - 9) * .38)
        if n in BUSH:
            if n in (48, 49, 50, 64):
                return pick(C.GREEN, 5.2 - 3.6 * d + .8 * l) if dark or d > .3 else sand()
            return pick(C.GREEN, 4.6 - 2.4 * d + 1.2 * l) if dark or d > .42 else sand()
        if n in CACTUS:
            return pick(C.GREEN, 4.8 - 2.6 * d + 1.4 * l) if dark or d > .3 else sand()
        if n in SEED:
            return pick(C.GOLD, 6.4 - 4.6 * d + .8 * l) if d > .22 else sand()
        if n in SIGN:
            v = y - 80
            if v < 24:                              # the board, with its frame
                u = x - 192
                if u in (0, 31) or v in (0, 23):
                    return pick(C.WOOD, 3)
                return pick(C.RED, 1) if dark and 1 < u < 30 and 1 < v < 22 else C.PAPER[7]
            return pick(C.WOOD, 4 + 2 * l - 2 * d) if dark else sand()
        if n in CAVE:
            return pick(C.STEEL, 4.5) if not dark else pick(C.DEEP, 1.2 - (x % 16) / 12)
        if n == FENCE:
            if dark:
                return pick(C.WOOD, 4.2 + 1.8 * (not self.on(x - 1, y)) - 1.5 * (not self.on(x + 1, y)))
            return self.far(x, y)
        if n == BRIDGE:
            v = y % 16
            if v < 2:
                return pick(C.WOOD, 6.5 - v)
            return pick(C.WOOD, 5.2 - v * .14 + .8 * (not self.on(x - 1, y))) if not dark else pick(C.WOOD, 1.2 - v / 14)
        if n == GAP or n == 27:
            return pick(C.DEEP, 6 - (y % 16) * .36)
        if n in SPOTS:
            return sand(-.6 * (n == 30) * (y % 16 > 13) * 5)
        return sand()

    def far(self, x, y):
        """Behind the fence of a bridge: the haze over the gorge."""
        return pick(C.SAND, 5.6 - (y % 16) * .12)

    def picture(self):
        out = [[self.sky(x, y) if y < self.contour[x] else self.ground(x, y) for x in range(self.w)] for y in range(self.h)]
        return [r + r[:16] for r in out] if self.wraps else out


def gorge(tiles, ink):
    """From above the bridge: two walls, the road on each side, and the sky between."""
    s = Scene(tiles, ink, False)
    s.contour = [0] * 80
    out = []
    for y in range(80):
        row = []
        for x in range(80):
            n = s.tile(x, y)
            row.append(s.sky(x, y) if n in CLOUDS or n == 0 else s.ground(x, y))
        out.append(row)
    return out


def fall(ink):
    """The view down: the river far below, between walls that get darker."""
    s = Scene([[99] * 6] * 6, ink, False)
    out = []
    for y in range(80):
        row = []
        for x in range(80):
            d, l = s.density(x, y), s.light(x, y)
            r = max(abs(x - 40), abs(y - 40)) / 40
            row.append(pick(C.ROCK, 1.8 + 5.4 * r - 4 * d + .8 * l))
        out.append(row)
    return out
