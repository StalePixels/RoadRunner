#!/usr/bin/env python3
"""Writes tools/map/map.json: every part of the tape, with its place in the
file, its address and how to decode it. check.py reads it. This program holds
the tables of the map; docs/map.md explains them."""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(os.path.dirname(HERE))]
import memory as mem, own

ITEMS = []
def item(id, kind, address, length, bank=0, **more):
    ITEMS.append({'id': id, 'kind': kind, 'pieces': [{'file': 1, 'offset': mem.offset(address, bank), 'length': length}],
                  'address': f'0x{address:04X}', **({'bank': bank} if bank else {}), **more})
def raw(id, kind, offset, length, **more):
    ITEMS.append({'id': id, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}], **more})

at = 0
for n, (name, size) in enumerate((('basic-header', 17), ('basic', 469), ('loader-header', 17), ('loader', 275), ('game', 45736), ('music', 3774))):
    raw(f'tape/{name}-start', 'block', at, 3)
    if n < 4:
        raw(f'tape/{name}', 'code' if n == 3 else 'basic' if n == 1 else 'header', at + 3, size, **({'address': '0xF800'} if n == 3 else {}))
    raw(f'tape/{name}-end', 'block', at + 3 + size, 1)
    at += size + 4

item('screens/loading', 'screen', 0x4000, 6912)
item('tables/plotters', 'words', 0x5B00, 16)
item('tables/state', 'state', 0x5B10, 59)
item('tables/beak-and-jumps', 'jumps', 0x5B4B, 101)
item('tables/empty', 'empty', 0x5BB0, 0x150)
for n, a in enumerate((0x5D00, 0x5D80)): item(f'maps/room{n}', 'map', a, 128, columns=16, rows=8, turned=True)
for n, a in enumerate((0x5E00, 0x5F00)): item(f'maps/road{n}', 'map', a, 256, columns=32, rows=8)
item('tables/work', 'empty', 0x6000, 0x300)
item('tiles/pictures', 'tiles', 0x6300, 71 * 32)
item('tiles/colours', 'attributes', 0x6BE0, 71 * 4)
item('sound/state', 'state', 0x6CFC, 0x59)
for n, name in enumerate(('peck', 'item', 'step', 'spare', 'jump', 'seed', 'burst')): item(f'sound/{name}', 'effect', 0x6D55 + n * 16, 16)
item('sound/curves', 'curves', 0x6DC5, 0x7A00 - 0x6DC5)
item('tables/mirror', 'mirror', 0x7A00, 256)
item('things/templates-at', 'words', 0x7B00, 92)
item('things/throws-at', 'words', 0x7B5C, 32)
item('things/temporary', 'state', 0x7B7C, 6)
item('things/throws', 'throws', 0x7B82, 24)
item('things/templates', 'templates', 0x7B9A, 46 * 8)
item('things/frames', 'words', 0x7D0A, 0x7DD6 - 0x7D0A)
item('things/icon-frames', 'words', 0x7DD6, 28)
item('things/spare', 'unknown', 0x7DF2, 14)
item('fall/list', 'falls', 0x7E00, 96)
item('fall/spare', 'unknown', 0x7E60, 6)
for name, a, end in (('0', 0x7E66, 0x7FD8), ('1', 0x7FD8, 0x81AA), ('2', 0x81AA, 0x834C), ('3', 0x834C, 0x854E), ('4', 0x854E, 0x8758),
                     ('5-and-7', 0x8758, 0x89AA), ('6', 0x89AA, 0x8BA7)):
    item(f'events/scene{name}', 'events', a, end - a)
item('things/scripts', 'scripts', 0x8BA7, 0x8E83 - 0x8BA7)
item('code/music-interrupt', 'code', 0x8E83, 0x8EE1 - 0x8E83)
for name, a, c, h, slot in own.SPRITES: item(f'sprites/{name}', 'sprite', a, c * h * 2, width_bytes=c, height=h, masked=True, rows='left and right in turn')
for n in (0, 1): item(f'sprites/spare{n}', 'sprite', 0xA4B1 + n * 64, 64, width_bytes=2, height=16, masked=True, rows='left and right in turn')
item('sprites/spare2', 'sprite', 0xA771, 64, width_bytes=2, height=16, masked=True, rows='left and right in turn')
item('sprites/spare3', 'sprite', 0xAAB1, 64, width_bytes=2, height=16, masked=True, rows='left and right in turn')
item('panel/bar', 'bars', 0xBCF1, 40)
for name, a, c in (('runner', 0xBD19, 7), ('coyote', 0xBE93, 8), ('middle', 0xC043, 17)):
    item(f'panel/{name}', 'bitmap', a, c * 48, width_bytes=c, height=48)
    item(f'panel/{name}-colours', 'attributes', a + c * 48, c * 6)
item('fall/view', 'sprite', 0xC3D9, 800, width_bytes=10, height=80, masked=False, rows='left and right in turn')
for i, (name, a, c, h) in enumerate(own.falls(mem.memory())): item(f'fall/{name}', 'sprite', a, c * h * 2, width_bytes=c, height=h, masked=True, rows='left and right in turn')
item('fall/spare1', 'sprite', 0xCE75, 64, width_bytes=2, height=16, masked=True, rows='left and right in turn')
TEXTS = (('title', 0xCEB5, 2), ('icons', 0xCFA7, 1), ('line', 0xD0E6, 1), ('ready', 0xD10C, 1), ('done', 0xD123, 1), ('over', 0xD134, 1), ('won', 0xD140, 1),
         ('window', 0xD176, 1), ('frame-runner', 0xD1E9, 1), ('frame-coyote', 0xD234, 1), ('starved', 0xD281, 1), ('caught', 0xD2EF, 1), ('menu', 0xF148, 1), ('keys', 0xF262, 1))
def text_end(m, a):
    while True:
        c = m[a]
        if c == 0: a += 3
        elif c == 1: a += 2
        elif c == 2: a += 2 if m[a + 1] == 0xFF else 3
        elif c == 3: a += 1
        elif c == 4: a += 3
        else:
            a += 1
            if c & 128: return a
M = mem.memory()
for name, a, n in TEXTS:
    e = a
    for _ in range(n): e = text_end(M, e)
    item(f'texts/{name}', 'text', a, e - a, count=n)
item('font/frame', 'font', 0xD360, 64)
item('starts/things', 'starts', 0xD3A0, 45)
item('starts/coyote', 'words', 0xD3CD, 8)
item('starts/scenes', 'scenes', 0xD3D5, 64)
item('maps/gorge', 'map', 0xD415, 25, columns=5, rows=5, turned=True)
item('code/game', 'code', 0xD42E, 0xED43 - 0xD42E)
item('tables/interrupts', 'empty', 0xED43, 0xEFEF - 0xED43)
item('code/interrupt', 'code', 0xEFEF, 11)
item('tables/empty2', 'empty', 0xEFFA, 6)
item('controls/names', 'names', 0xF000, 40)
item('controls/sets', 'controls', 0xF028, 24)
item('code/menu', 'code', 0xF040, 0xF148 - 0xF040)
item('music/periods', 'words', 0xC000, 0x100 + 0xA8, bank=3)
item('music/player', 'code', 0xC1A8, 0xC827 - 0xC1A8, bank=3)
item('music/songs', 'songs', 0xC827, 18, bank=3)
item('music/orders', 'orders', 0xC839, 27, bank=3)
item('music/patterns-at', 'words', 0xC854, 36, bank=3)
item('music/lists', 'lists', 0xC878, 0xC9A2 - 0xC878, bank=3)
item('music/credit', 'text-plain', 0xC9A2, 0xC9F1 - 0xC9A2, bank=3)
item('music/patterns', 'patterns', 0xC9F1, 0xCEBE - 0xC9F1, bank=3)

if __name__ == '__main__':
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in ITEMS) + '\n]\n')
    print(len(ITEMS), 'items')
