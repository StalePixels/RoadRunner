#!/usr/bin/env python3
"""Decodes every item of map.json from original/ROADRUNN.TAP, writes the
pictures, texts and lists to build/map/check/, and lists the bytes of the file
that are in no item. It stops at the first item that does not fit."""
import json, os, sys, zlib
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.dirname(HERE)]
import memory as mem
import make
OUT = os.path.join(mem.ROOT, 'build', 'map', 'check')
data = mem.tape()
items = {i['id']: i for i in json.load(open(os.path.join(HERE, 'map.json')))}
m, b3 = mem.memory(), mem.bank3()
SCRIPT = {0x10: 2, 0x11: 2, 0x12: 1, 0x13: 2, 0x14: 1, 0x15: 3, 0x16: 5, 0x17: 0, 0x19: 2, 0x1A: 3, 0x1B: 6, 0x1C: 0, 0x1E: 3, 0x1F: 0}
count = {}

def fail(i, why):
    sys.exit(f"{i['id']}: {why}")
def inside(i, a, kind, group=None):
    """An address must be the start of an item of this kind."""
    if not any(j['kind'] == kind and int(j['address'], 0) == a and not j.get('bank') for j in items.values() if 'address' in j):
        fail(i, f'0x{a:04X} is not the start of a {kind}')
def png(name, rows, colours):
    from PIL import Image
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette([v for c in colours for v in c])
    im.putdata([v for r in rows for v in r])
    path = os.path.join(OUT, name + '.png'); os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
BW = [(0, 0, 0), (255, 255, 255), (200, 0, 200)]
seen_scripts = {}
def script(i, a):
    """Follows a script to all its ends."""
    todo = [a]
    while todo:
        a = todo.pop()
        while a not in seen_scripts:
            if not 0x8BA7 <= a < 0x8E83: fail(i, f'a script goes to 0x{a:04X}')
            op, g = m[a], m[a + 1:]
            seen_scripts[a] = 1 + SCRIPT.get(op, 0)
            if op == 0x12: todo.append(a + 1 - g[0]); break
            if op == 0x13: todo.append(g[0] | g[1] << 8); break
            if op == 0x19: todo.append(g[0] | g[1] << 8)
            if op == 0x1A: todo.append(g[1] | g[2] << 8)
            if op == 0x1B and g[3] & 1: todo.append(g[4] | g[5] << 8)
            if op == 0x15:
                t = g[0] | g[1] << 8
                if t < 0x7E00: inside_frames(i, t)
                else: inside(i, t, 'sprite')
            if op in (0x1C, 0x1F): break
            a += seen_scripts[a]
def inside_frames(i, t):
    inside(i, mem.word(m, t), 'sprite')

ends = []
for name, i in items.items():
    size = sum(p['length'] for p in i['pieces'])
    for p in i['pieces']:
        if p['offset'] + p['length'] > len(data): fail(i, 'is outside the file')
        ends.append((p['offset'], p['offset'] + p['length'], name))
    k = i['kind']; count[k] = count.get(k, 0) + 1
    if k == 'code' or 'address' not in i: continue
    a = int(i['address'], 0); src = b3 if i.get('bank') else m; o = a - 0xC000 if i.get('bank') else a
    here = src[o:o + size]
    if bytes(here) != data[i['pieces'][0]['offset']:][:size]: fail(i, 'its address and its place in the file do not agree')
    if k == 'sprite':
        rows = mem.snake(m, a, i['width_bytes'], i['height'], i['masked'])
        if size != i['width_bytes'] * i['height'] * (2 if i['masked'] else 1): fail(i, 'size')
        png(name, [[2 if v is None else v for v in r] for r in rows], BW)
    elif k == 'bitmap':
        w = i['width_bytes']; png(name, [[here[y * w + x // 8] >> (7 - x % 8) & 1 for x in range(w * 8)] for y in range(i['height'])], BW)
    elif k == 'tiles':
        rows = [[0] * 256 for _ in range(80)]
        for n in range(71):
            for y, r in enumerate(mem.tile(m, n)[0]):
                for x, v in enumerate(r): rows[n // 16 * 16 + y][n % 16 * 16 + x] = v or 0
        png(name, rows, BW)
    elif k == 'map':
        turn = (lambda v: (v & 31) << 3 | v >> 5) if i.get('turned') else (lambda v: v)
        ns = [turn(v) for v in here]
        if max(ns) > 70: fail(i, 'a tile that is not there')
        rows = [[v or 0 for c in range(i['columns']) for v in mem.tile(m, ns[r * i['columns'] + c])[0][y]] for r in range(i['rows']) for y in range(16)]
        png(name, rows, BW)
    elif k == 'text':
        e = a
        for _ in range(i['count']): e = make.text_end(m, e)
        if e != a + size: fail(i, 'the text ends somewhere else')
    elif k == 'templates':
        for t in range(a, a + size, 8):
            p = mem.word(m, t + 4)
            if m[t] & 2: inside(i, p, 'sprite')
            else: inside_frames(i, p)
    elif name == 'things/templates-at' or name == 'things/throws-at':
        for t in range(a, a + size, 2):
            v = mem.word(m, t)
            if not (0x7B82 <= v < 0x7D0A): fail(i, f'0x{v:04X} is no template')
    elif name in ('things/frames', 'things/icon-frames'):
        for t in range(a, a + size, 2):
            # 0x7DCE: the pieces of the bar. 0x7D38: 0x9D21 is inside a picture, and nothing uses it
            if not (0x7DCE <= t < 0x7DD6 or t == 0x7D38): inside_frames(i, t)
    elif k == 'throws':
        for t in range(a, a + size, 4):
            if m[t + 1] & 1: script(i, mem.word(m, t + 2))
    elif k == 'events':
        t, last = a, -1
        while mem.word(m, t) != 0xFFFF:
            when, kind = mem.word(m, t), m[t + 2]
            if when < last or kind > 45:                    # scene 6: one byte too many
                if name != 'events/scene6': fail(i, f'0x{t:04X} is no event')
                t = None; break
            if m[t + 5] & 1: script(i, mem.word(m, t + 6))      # it follows a script
            last = when; t += 8
        if t and t + 2 != a + size: fail(i, 'the list ends somewhere else')
    elif k == 'falls':
        for x, y, c, h, p in make.own.fall_records(m):
            if y < 192 or x: pass
            inside(i, p, 'sprite')
    elif name == 'music/patterns-at':
        for t in range(0, size, 2):
            v = here[t] | here[t + 1] << 8
            if v and not 0xC9F1 <= v < 0xCEBE: fail(i, f'0x{v:04X} is no pattern')
for a in (0x8BCC, 0x8E60, 0x8E3B, 0x8E76): script(items['things/scripts'], a)
ends.sort(); at = gap = 0
for s, e, name in ends:
    if s < at: sys.exit(f'{name} starts inside the item before it')
    if s > at: print(f'in no item: {at} to {s - 1} in the file, {s - at} bytes, from address 0x{at - mem.MAIN_AT + mem.MAIN:04X}'); gap += s - at
    at = e
if at != len(data): print(f'in no item: {at} to the end'); gap += len(data) - at
cover = set()
for a, n in seen_scripts.items(): cover |= set(range(a, a + n))
free = sorted(set(range(0x8BA7, 0x8E83)) - cover)
print(len(items), 'items decoded:', ', '.join(f'{n} {k}' for k, n in sorted(count.items())))
print('bytes in no item:', gap, '| script bytes that nothing reaches:', len(free), [hex(v) for v in free[:12]])
