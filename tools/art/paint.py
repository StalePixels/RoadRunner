"""Chooses the program that paints a picture, and writes the palettes."""
import os
import colours as C
import scene
import own

def lift(c):
    return tuple(v * 255 // 7 for v in c)

def slot_of(name):
    return next((s[4] for s in own.SPRITES if s[0] == name), None)

def palette_of(name):
    slot = slot_of(name)
    table = C.PLAY if slot is None else C.SPRITES[slot] + [(0, 0, 0)] * 240
    return [v for c in table for v in lift(c)]

def picture(name, m, rows):
    if slot_of(name) is not None:
        import sprite
        return sprite.picture(name, rows)
    s = next((s for s in own.SCENES if s[0] == name), None)
    if s and name == 'gorge':
        return scene.gorge(own.scene_tiles(m, s), rows)
    if s:
        return scene.Scene(own.scene_tiles(m, s), rows, s[5] == own.RUN).picture()
    if name == 'fall':
        return scene.fall(rows)
    import sprite
    return sprite.falling(name, rows)

def nxp(colours):
    """Two bytes for each colour: RRRGGGBB, then the low bit of blue."""
    return bytes(b for r, g, b3 in colours for b in (r << 5 | g << 2 | b3 >> 1, b3 & 1))

def write_palettes():
    for name, table in (('play', C.PLAY), ('sprites', [c for s in C.SPRITES for c in s])):
        with open(os.path.join(own.MASKS, name + '.nxp'), 'wb') as f:
            f.write(nxp(table))

def sheet(path, names, everything):
    """The original beside each picture, 4 times larger."""
    import fnmatch
    from PIL import Image
    ims = []
    for name, bits, rows in everything:
        if names and not any(fnmatch.fnmatch(name, n) for n in names):
            continue
        w, h = len(rows[0]), len(rows)
        im = Image.new('RGB', (w * 2 + 6 if bits == 4 else w, h + 2 if bits == 4 else h), (200, 170, 90))
        done = Image.open(os.path.join(own.PNGS, name + '.png'))
        rgb = done.convert('RGB')
        for y in range(h):
            for x in range(w):
                if bits == 4 and rows[y][x] is not None:
                    im.putpixel((x, y), (0, 0, 0) if rows[y][x] else (255, 255, 255))
                if bits == 8 or done.getpixel((x, y)) != own.CLEAR:
                    im.putpixel((x + (w + 2 if bits == 4 else 0), y), rgb.getpixel((x, y)))
        ims.append(im)
    scale = 4 if ims[0].width < 200 else 2
    across, x, y, tall, places = 1600 // scale, 0, 0, 0, []
    for im in ims:
        if x + im.width > across:
            x, y, tall = 0, y + tall, 0
        places.append((x, y)); x += im.width + 2; tall = max(tall, im.height + 2)
    out = Image.new('RGB', (across, y + tall), (200, 170, 90))
    for im, at in zip(ims, places):
        out.paste(im, at)
    out.resize((out.width * scale, out.height * scale), 0).save(path)
