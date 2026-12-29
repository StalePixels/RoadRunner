#!/usr/bin/env python3
"""src/sound/player.c against the original: every AY register at every tick, for
the three tunes, for each effect alone, and for effects over each other."""
import ctypes, os, random, subprocess, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'rules'))
from original import Original, ROOT
out = os.path.join(ROOT, 'build', 'test', f'sound-{os.getpid()}.so'); os.makedirs(os.path.dirname(out), exist_ok=True)
subprocess.run(['cc', '-DHOST', '-O1', '-Wall', '-shared', '-fPIC', '-I' + os.path.join(ROOT, 'src'), '-o', out, '-x', 'c', '-',
                os.path.join(ROOT, 'src', 'audio', 'player.c')], input=b'#include <stdint.h>\nuint8_t tune_data[16384], fx_data[256];\nconst uint8_t *tune_base = tune_data - 0xC000, *fx_base = fx_data - 0x6D00;', check=True)
L = ctypes.CDLL(out); os.unlink(out)
bad = 0
AY = lambda name: bytes((ctypes.c_uint8 * 11).in_dll(L, name))
STOP = 0x4000                                   # a HALT-free place of our own to return to
def call(o, a, hl=None):
    """Runs a routine of the original to its RET. The test writes the call."""
    code = b'\xf3' + (b'\x21' + bytes([hl & 255, hl >> 8]) if hl is not None else b'') + b'\xcd' + bytes([a & 255, a >> 8]) + b'\x00\x18\xfe'
    o.set(STOP, code); o.L.m_jump(STOP)
    end = STOP + len(code) - 3
    r = o.run(end, frames=20); assert r == end, hex(r)
def fresh():
    o = Original(True)
    (ctypes.c_uint8 * 16384).in_dll(L, 'tune_data')[:3774] = ctypes.string_at(o.L.m_bank3(), 3774)
    (ctypes.c_uint8 * 256).in_dll(L, 'fx_data')[:] = o.get(0x6d00, 256)
    o.run(0xf062, frames=20)
    (ctypes.c_uint8 * 11).in_dll(L, 'music_ay')[:] = bytes(11)
    L.music_stop(); L.music_tick()
    o.L.m_ay()[7] = 0x3f if tune == 1 else mixer
    return o
tune = mixer = 1
for tune, ticks in ((1, 700), (0, 6000), (2, 900)):
    o = fresh(); call(o, 0x8ea7, 0x0f00 | tune); L.music_start(tune); err = None
    BIN = b'\xf3\x01\xfd\x7f\x3e\x13\xed\x79\xcd\xbc\xc2\x00\x18\xfe'
    last = 0
    for t in range(ticks):
        o.set(STOP, BIN); o.L.m_jump(STOP); assert o.run(STOP + 11, frames=20) == STOP + 11
        L.music_tick(); a, b = AY('music_ay'), ctypes.string_at(o.L.m_ay(), 11)
        if any(a[8:11]): last = t
        if t and a != b: err = f'tick {t}: {a.hex(" ")}, the original has {b.hex(" ")}'; break
    mixer = AY('music_ay')[7]
    print(f'tune {tune}:', err or f'{ticks} ticks equal, last sound at {last}'); bad += bool(err)
FX = (0x6d55, 0x6d65, 0x6d75, 0x6d85, 0x6d95, 0x6da5, 0x6db5)
def effects(name, plan, ticks):
    global bad
    o = fresh(); L.fx_stop(); err = None
    for t in range(ticks):
        for r in plan(t): call(o, 0xeb40, r); L.fx_start(r)
        call(o, 0xebd3); L.fx_tick(); a, b = AY('fx_ay'), ctypes.string_at(o.L.m_ay(), 11)
        # a silent machine can hold other numbers in registers that nothing hears
        if a[7:8] != b[7:8] or any(a[i] != b[i] for k in range(3) if not (a[7] >> k & 1 and a[7] >> (k + 3) & 1) for i in (2 * k, 2 * k + 1, 8 + k)) or (a[7] & 56 != 56 and a[6] != b[6]):
            err = f'tick {t}: {a.hex(" ")}, the original has {b.hex(" ")}'; break
    if err: print(name, err); bad += 1
    return not err
ok = sum(effects(f'effect {r:04x}', lambda t: [r] if t == 0 else [], 90) for r in FX)
rng = random.Random(1)
ok2 = sum(effects(f'mix {k}', lambda t: [rng.choice(FX)] if rng.random() < .15 else [], 400) for k in range(5))
print(f'effects: {ok} of {len(FX)} alone and {ok2} of 5 mixes equal')
sys.exit(bad > 0)
