#!/usr/bin/env python3
"""The program on the Next. play.py [--hz 60] [--jobs N] CHECK ...

  lockstep   the rules in all 8 scenes to their end, against rules/host.c
  sprites    each scene to its end: sprite memory against the PNGs of art/own,
             frames with no new picture, and the length of a pass
  music      what goes to the AY chips on the title page, against the original
  worst      all 14 places with the largest picture: frames with no new picture
  whole      a game from the menu to the ending and the title again

A number after the name takes one scene, as sprites:6. Endless energy.
"""
import argparse, concurrent.futures, os, re, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'map')]
import own, memory as mem
ART = {s[1]: s for s in own.SPRITES}
CELLS = {}

def run(name, seconds, lua, **env):
    subprocess.run([os.path.join(HERE, 'next.sh'), name, str(seconds), lua], env={**os.environ, **{k: str(v) for k, v in env.items()}}, stdout=subprocess.DEVNULL)
    return os.path.join(ROOT, 'build', 'test', 'next', name, 'log')

def cells(address):
    """The 16x16 pieces of a picture as the hardware has them, from its PNG."""
    if address not in CELLS:
        from PIL import Image
        name, _, columns, rows, slot = ART[address]
        im = Image.open(os.path.join(ROOT, 'art', 'own', name + '.png')); out = []
        for cy in range((rows + 15) // 16):
            for cx in range((columns + 1) // 2):
                px = [im.getpixel((cx * 16 + x, cy * 16 + y)) if cx * 16 + x < im.width and cy * 16 + y < im.height else 3 for y in range(16) for x in range(16)]
                out.append((cx, cy, bytes(px[i] << 4 | px[i + 1] for i in range(0, 256, 2))))
        CELLS[address] = columns, slot, out
    return CELLS[address]

def between(a, b, f):
    d = b - a & 255
    if d <= 24: return a + (f * d >> 5) & 255
    d = a - b & 255
    return a - (f * d >> 5) & 255 if d <= 24 else b

def expected(m, things, last, item, f):
    """The sprites from the first one on, by the map's rule for the picture of a thing."""
    out = []
    for i in [0] + list(range(15, 0, -1)):
        t = things[i * 22:i * 22 + 22]; on, lx, ly = last[i * 3:i * 3 + 3]
        flags, x, y = t[0], t[2], t[4]
        if not flags & 1 or t[16] & 4 or (i == 0 and item[0] == 8 and item[1] & 1): continue
        if on: x, y = between(lx, x, f), between(ly, y, f)
        art, back, mirror = t[7] | t[8] << 8, 0, flags >> 4 & 1
        if not flags & 2:
            if flags & 4: k = t[6] >> 2 & 3
            elif flags & 8: k = y >> 2 & 1
            else:
                back = x & 4
                if flags & 32: k = (not back) if mirror else back > 0
                else: k = 3 - (x + 8 >> 2 & 3) if mirror else x >> 2 & 3
            art = mem.word(m, art + 2 * int(k))
        columns, slot, parts = cells(art)
        left, top = x - back + 8 * mirror, (y - 256 if y >= 0xC0 else y) + 8
        for cx, cy, data in parts:
            px = left + (columns * 8 - 16 - 16 * cx if mirror else 16 * cx)
            out.append((px + 32 & 511, top + 16 * cy + 32 & 511, slot, mirror, data))
    return out

def sprites(scene, hz):
    log = run(f'sprites{scene}', 116 if scene % 2 == 0 else 88, '@smooth.lua', RR_SCENE=scene, RR_HZ=hz)
    m, n, bad, text = mem.memory(), 0, [], ''
    for line in open(log):
        w = line.split()
        if w[0] != 'SPRITES':
            text = line.strip(); continue
        things, last, item, attrs, pats = (bytes.fromhex(v) for v in w[2:])
        got = []
        for i in range(128):
            a = attrs[i * 8:i * 8 + 5]
            if a[3] & 0x80:
                p = (a[3] & 63) * 256 + (a[4] >> 6 & 1) * 128
                got.append((a[0] | (a[2] & 1) << 8, a[1] | (a[4] & 1) << 8, a[2] >> 4, a[2] >> 3 & 1, pats[p:p + 128]))
        n += 1
        if not any(got == expected(m, things, last, item, f) for f in range(33)): bad.append(w[1])
    r = re.search(r'(\d+) passes in ([\d.]+) s, (\d+) frames, (\d+) late, most sprites (\d+), missed (\d+)', text)
    if not r: return f'scene {scene}: did not end: {text}', 1
    ok = not bad and n > 20 and r[4] == '0' and r[6] == '0'
    return f'{text}; {n} moments, {len(bad)} with other sprites {bad[:5] or ""}', not ok

def lockstep(scene, hz):
    log = run(f'lock{scene}', 118 if scene % 2 == 0 else 90, '@lockstep.lua', RR_SCENE=scene, RR_SEED=11 + scene, RR_CHEAT=1, RR_HZ=hz)
    p = subprocess.run([sys.executable, os.path.join(HERE, 'lockstep.py'), log], capture_output=True, text=True)
    return p.stdout.strip() or p.stderr[-300:], p.returncode

def music(_, hz):
    p = subprocess.run([sys.executable, os.path.join(HERE, 'chips.py'), run('chips', 40, '@chips.lua', RR_HZ=hz)], capture_output=True, text=True)
    return p.stdout.strip() or p.stderr[-300:], p.returncode

def worst(scene, hz):
    t = open(run(f'worst{scene}', 58, '@worst.lua', RR_SCENE=scene or 7, RR_HZ=hz)).read().strip()
    return t, ' 0 late' not in t or 'missed 0' not in t

def whole(_, hz):
    t = open(run('whole', 185, '@whole.lua', RR_HZ=hz)).read()
    seen = re.findall(r'play scene (\d)', t)
    return f'whole game: scenes {" ".join(seen)}', seen[:9] != list('012345670')

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('checks', nargs='+'); p.add_argument('--hz', type=int, default=50); p.add_argument('--jobs', type=int, default=2)
    a = p.parse_args(); bad = 0; plan = []
    for c in a.checks:
        name, _, n = c.partition(':')
        plan += [(globals()[name], int(s)) for s in (n or ('01234567' if name in ('lockstep', 'sprites') else '0'))]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        for text, wrong in pool.map(lambda j: j[0](j[1], a.hz), plan):
            print('BAD ' if wrong else 'ok  ', text, flush=True); bad += bool(wrong)
    sys.exit(bad > 0)

if __name__ == '__main__':
    main()
