#!/usr/bin/env python3
"""The AY registers that the Next writes, against the original's title tune.
chips.py LOG: the log is from next.sh with @chips.lua."""
import ctypes, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'rules'))
from original import Original
lines = [l.split() for l in open(sys.argv[1]) if l.startswith('AY 0')]
got = [bytes.fromhex(l[3]) for l in lines]; at = [float(l[2]) for l in lines]
o = Original(True); o.run(0xf062, frames=20)
code = b'\xf3\x21\x00\x0f\xcd\xa7\x8e\x00\x18\xfe'; o.set(0x4000, code); o.L.m_jump(0x4000); o.run(0x4007, frames=20)
tick = b'\xf3\x01\xfd\x7f\x3e\x13\xed\x79\xcd\xbc\xc2\x00\x18\xfe'
want = []
for _ in range(1500):
    o.set(0x4000, tick); o.L.m_jump(0x4000); o.run(0x400b, frames=20); want.append(ctypes.string_at(o.L.m_ay(), 11))
start = next(i for i, g in enumerate(got) if any(g[8:11]))
n = 0
while start + n < len(got) and n < 1500 and got[start + n] == want[n]: n += 1
gaps = [b - a for a, b in zip(at[start:start + n], at[start + 1:start + n])]
print(f'title tune: {n} ticks equal; a tick is {min(gaps) * 1000:.2f} to {max(gaps) * 1000:.2f} ms, {1 / (sum(gaps) / len(gaps)):.2f} a second')
if n < 500: print('then', got[start + n].hex(' '), 'and the original', want[n].hex(' ')); sys.exit(1)
