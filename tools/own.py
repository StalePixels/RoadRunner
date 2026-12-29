#!/usr/bin/env python3
"""The pictures that gfx/pictures.json cannot describe: sprites with rows that
go right and left in turn, and scenes that the original builds from tiles.

    tools/own.py list
    tools/own.py paint [NAME ...]   runs tools/art, and writes art/own/*.png and gfx/own/*.msk
    tools/own.py check              every PNG against its mask and the original
    tools/own.py sheet FILE [NAME]  the original beside the pictures
    tools/own.py blob FILE HEADER   the data for the NEX, and its table in C

A mask is the finished index XOR the original's pixel: all bits set for a set
bit, 0 for any other. A sprite has 4 bits for each pixel, two pixels a byte and
the left one in the high half. A scene has 8. git has the masks and not the
PNGs. docs/map.md describes the originals.
"""
import fnmatch, os, struct, sys
TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(TOP, 'tools', 'map'), os.path.join(TOP, 'tools', 'art')]
import memory as mem

CLEAR = 3                       # the transparent index of a sprite
MASKS, PNGS = os.path.join(TOP, 'gfx', 'own'), os.path.join(TOP, 'art', 'own')

# name, address, bytes across, rows, slice of the sprite palette
def frames(name, first, count, columns, rows, slot):
    return [(f'{name}{i}' if count > 1 else name, first + i * columns * rows * 2, columns, rows, slot) for i in range(count)]
RUNNER, COYOTE, WARM, COOL = range(4)
SPRITES = (
    frames('run', 0x8EE1, 4, 3, 32, RUNNER) + frames('fast', 0x91E1, 4, 3, 32, RUNNER) + frames('peck', 0x94E1, 1, 3, 32, RUNNER)
    + frames('duck', 0x95A1, 1, 3, 32, RUNNER) + frames('jump', 0x9661, 2, 3, 32, RUNNER)
    + frames('roller', 0x97E1, 2, 3, 32, COYOTE) + frames('board', 0x9961, 2, 3, 32, COYOTE) + frames('pot', 0x9AE1, 2, 3, 32, COYOTE)
    + frames('rocket', 0x9C61, 2, 5, 14, COYOTE)
    + frames('digs', 0x9D79, 4, 2, 16, WARM) + frames('gopher', 0x9E79, 3, 2, 16, WARM) + frames('runs', 0x9F39, 2, 3, 16, WARM)
    + frames('snail', 0x9FF9, 2, 3, 16, COOL) + frames('mouse', 0xA0B9, 2, 3, 16, COOL) + frames('bee', 0xA179, 2, 3, 16, WARM)
    + frames('butterfly', 0xA239, 2, 3, 16, COOL) + frames('scorpion', 0xA2F9, 2, 3, 16, WARM) + frames('tortoise', 0xA3B9, 2, 3, 16, COOL)
    + frames('tnt', 0xA479, 1, 2, 14, WARM) + frames('toy', 0xA531, 4, 3, 24, WARM)
    + frames('bomb', 0xA7B1, 2, 2, 16, COOL) + frames('rolling', 0xA831, 2, 3, 16, COOL) + frames('arrow', 0xA8F1, 2, 3, 16, WARM)
    + frames('weight', 0xA9B1, 1, 2, 16, COOL) + frames('trap', 0xA9F1, 1, 2, 16, COOL) + frames('bolt', 0xAA31, 1, 2, 16, WARM)
    + frames('dart', 0xAA71, 1, 2, 16, WARM) + frames('hammer', 0xAB71, 1, 2, 16, WARM) + frames('drill', 0xAAF1, 2, 2, 16, COOL)
    + frames('apple', 0xABB1, 1, 2, 16, WARM) + frames('weed', 0xABF1, 2, 3, 24, WARM) + frames('bird', 0xAD11, 2, 3, 14, COOL)
    + frames('cloud', 0xADB9, 4, 3, 16, COOL) + frames('barrel', 0xAF39, 2, 3, 16, WARM) + frames('saucer', 0xAFF9, 2, 3, 16, COOL)
    + frames('stilts', 0xB0B9, 2, 2, 32, WARM) + frames('skate', 0xB1B9, 2, 3, 14, COOL)
    + frames('seed', 0xB261, 4, 2, 12, WARM) + frames('badseed', 0xB321, 4, 2, 12, COOL)
    + frames('burst', 0xB3E1, 4, 2, 16, WARM) + frames('puff', 0xB4E1, 4, 2, 16, WARM)
    + frames('icon', 0xB5E1, 9, 2, 16, WARM)
    + frames('icon2r', 0xB821, 2, 3, 16, WARM) + frames('heartr', 0xB8E1, 2, 3, 16, WARM) + frames('smallr', 0xB9A1, 2, 3, 16, WARM)
    + frames('iconjr', 0xBA61, 2, 3, 16, WARM) + frames('iconpr', 0xBB21, 2, 3, 16, WARM) + frames('appler', 0xBBE1, 2, 3, 16, WARM)
    + frames('p200', 0xBCA1, 1, 2, 10, WARM) + frames('p400', 0xBCC9, 1, 2, 10, WARM))

# name, map address, map columns, tiles across, tiles down, form
ROOM, RUN, PLAIN = 'room', 'run', 'plain'
SCENES = [('room0', 0x5D00, 16, 14, 8, ROOM), ('room1', 0x5D80, 16, 14, 8, ROOM),
          ('road0', 0x5E00, 32, 32, 8, RUN), ('road1', 0x5F00, 32, 32, 8, RUN), ('gorge', 0xD415, 5, 5, 5, PLAIN)]
VIEW = ('fall', 0xC3D9, 10, 80)         # address, bytes across, rows. No AND bytes
FALLS = 0x7E00                          # 16 records of 6 bytes. docs/map.md


def sprite_pixels(m, s):
    return mem.snake(m, s[1], s[2], s[3])


def scene_tiles(m, s):
    """Tile numbers, by row. A room and the gorge have their numbers turned."""
    turn = (lambda v: v) if s[5] == RUN else (lambda v: (v & 31) << 3 | v >> 5)
    return [[turn(m[s[1] + r * s[2] + c]) for c in range(s[3])] for r in range(s[4])]


def scene_pixels(m, s):
    rows = []
    for line in scene_tiles(m, s):
        t = [mem.tile(m, n)[0] for n in line]
        rows += [[v for one in t for v in one[y]] for y in range(16)]
    return rows


def fall_records(m):
    """The Coyote in the gorge, smaller and smaller: x and y on the screen, bytes across, rows, address."""
    out, seen = [], set()
    for i in range(16):
        r = m[FALLS + i * 6:FALLS + i * 6 + 6]
        d = r[0] | r[1] << 8
        x, y = (d & 31) * 8, (d >> 8 & 7) | (d >> 2 & 0x38) | (d >> 5 & 0xC0)
        out.append((x, y, r[3], r[2] * 2, r[4] | r[5] << 8))
    return out


def falls(m):
    """Each picture of the fall once: name, address, bytes across, rows."""
    out = {}
    for x, y, c, h, a in fall_records(m):
        if a >= 0xC6F9 and a + c * h * 2 <= 0xCEB5:
            out.setdefault(a, (c, h))
    return [(f'falls{i}', a, c, h) for i, (a, (c, h)) in enumerate(sorted(out.items()))]


def everything(m):
    """name, bits for each pixel, rows of the original's pixels."""
    for s in SPRITES:
        yield s[0], 4, sprite_pixels(m, s)
    for s in SCENES:
        yield s[0], 8, scene_pixels(m, s)
    yield VIEW[0], 8, mem.snake(m, VIEW[1], VIEW[2], VIEW[3], masked=False)
    for name, a, c, h in falls(m):
        yield name, 8, mem.snake(m, a, c, h)


def mask_of(bits, rows, pixels):
    full = 15 if bits == 4 else 255
    flat = [p ^ (full if v == 1 else 0) for line, row in zip(pixels, rows) for p, v in zip(line, row)]
    return bytes(flat) if bits == 8 else bytes(flat[i] << 4 | flat[i + 1] for i in range(0, len(flat), 2))


def unmask(bits, rows, data):
    full = 15 if bits == 4 else 255
    if bits == 4:
        data = [v for b in data for v in (b >> 4, b & 15)]
    w = len(rows[0])
    return [[data[y * w + x] ^ (full if v == 1 else 0) for x, v in enumerate(row)] for y, row in enumerate(rows)]


def main():
    from PIL import Image
    if len(sys.argv) < 2 or sys.argv[1] not in ('list', 'paint', 'check', 'sheet', 'blob'):
        sys.exit(__doc__)
    what, args = sys.argv[1], sys.argv[2:]
    if what == 'blob':
        import blob
        return blob.write(args[0], args[1])
    m = mem.memory()
    if what == 'list':
        for name, bits, rows in everything(m):
            print(name, f'{len(rows[0])}x{len(rows)}', bits)
        return
    if what == 'paint':
        import paint
        os.makedirs(MASKS, exist_ok=True)
        os.makedirs(PNGS, exist_ok=True)
        n = 0
        for name, bits, rows in everything(m):
            if args and not any(fnmatch.fnmatch(name, a) for a in args):
                continue
            pixels = paint.picture(name, m, rows)
            im = Image.new('P', (len(rows[0]), len(rows)))
            im.putpalette(paint.palette_of(name))
            im.putdata([v for line in pixels for v in line])
            im.save(os.path.join(PNGS, name + '.png'))
            with open(os.path.join(MASKS, name + '.msk'), 'wb') as f:
                f.write(mask_of(bits, rows, pixels))
            n += 1
        paint.write_palettes()
        print(n, 'painted')
        return
    if what == 'check':
        bad = n = 0
        for name, bits, rows in everything(m):
            with open(os.path.join(MASKS, name + '.msk'), 'rb') as f:
                got = unmask(bits, rows, f.read())
            png = Image.open(os.path.join(PNGS, name + '.png'))
            if [v for line in got for v in line] != list(png.getdata()):
                bad += 1
                print(name, 'differs')
            n += 1
        print(n, 'checked,', bad, 'different')
        sys.exit(bad > 0)
    import paint
    paint.sheet(args[0], args[1:], everything(m))


if __name__ == '__main__':
    main()
