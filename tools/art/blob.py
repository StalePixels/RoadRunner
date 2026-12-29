"""Joins the masks of gfx/own into one file for the NEX, and writes the table in
C. The build needs no original for this: sizes and places come from own.py.

Sprites come first, by address, as the table. Then the scenes, in strips of 16
pixels, each strip from its top row to its last. Then the view of the fall and
the pictures of the Coyote in it.
"""
import os
import own

FALLS = [(0xC6F9, 8, 30), (0xC8D9, 8, 24), (0xCA59, 6, 22), (0xCB61, 6, 20), (0xCC51, 4, 16), (0xCCD1, 4, 8), (0xCD11, 3, 6),
         (0xCD35, 2, 16), (0xCD75, 2, 16), (0xCDB5, 2, 16), (0xCDF5, 2, 16), (0xCE35, 2, 16)]

def read(name, size):
    with open(os.path.join(own.MASKS, name), 'rb') as f:
        data = f.read()
    if len(data) != size:
        raise SystemExit(f'gfx/own/{name} has {len(data)} bytes, not {size}')
    return data

def write(path, header):
    out, rows, pattern, places = bytearray(), [], 0, {}
    for name, a, columns, h, slot in sorted(own.SPRITES, key=lambda s: s[1]):
        out += read(name + '.msk', columns * 4 * h)
        rows.append((a, columns, h, pattern, slot))
        pattern += (columns + 1) // 2 * ((h + 15) // 16)
    if pattern > 255:
        raise SystemExit(f'{pattern} patterns, and a number has one byte')
    for name, _, _, across, down, _ in own.SCENES:
        w, h = across * 16, down * 16
        data = read(name + '.msk', w * h)
        places[name] = len(out)
        for strip in range(across):
            for y in range(h):
                out += data[y * w + strip * 16:y * w + strip * 16 + 16]
    places['fall'] = len(out)
    out += read('fall.msk', 6400)
    places['falls'] = len(out)
    for i, (a, c, h) in enumerate(FALLS):
        out += read(f'falls{i}.msk', c * 8 * h)
    with open(path, 'wb') as f:
        f.write(out)
    pal = read('sprites.nxp', 128)
    with open(header, 'w') as f:
        w = lambda *a: print(*a, file=f)
        w('/* tools/own.py writes this file. The pictures that gfx/own has masks for. */')
        w('#ifndef ART_H\n#define ART_H\n')
        w(f'#define ART_SIZE {len(out)}UL\n#define SPRITES {len(rows)}\n#define PATTERNS {pattern}\n#define FALLS {len(FALLS)}')
        for name, at in places.items():
            w(f'#define ART_{name.upper()} {at}UL')
        w('\n/* address in the original, bytes across, rows, first pattern, slice of the palette. By address. */')
        w('#define SPRITE_ROWS \\\n    ' + ', \\\n    '.join('{ 0x%04X, %d, %d, %d, %d }' % r for r in rows))
        w('\n/* address, bytes across, rows */')
        w('#define FALL_ROWS \\\n    ' + ', \\\n    '.join('{ 0x%04X, %d, %d }' % r for r in FALLS))
        w('\n#define SPRITE_COLOURS \\\n    ' + ', \\\n    '.join(', '.join('0x%02X' % b for b in pal[i:i + 16]) for i in range(0, 128, 16)))
        w('\n#endif')
