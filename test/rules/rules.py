#!/usr/bin/env python3
"""src/rules against the original, pass by pass. rules.py [SCENE ...] [--seeds N]

Both get the same keys and the same random numbers. The things and the state
must be equal at the start of each pass, and the sounds that a pass asks for.
"""
import argparse, ctypes, os, random, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from original import Original, PASS, ROOT, HERE

STATE = [0x5b13, 0x5b15, 0x5b16, 0x5b14, 0x5b10, 0x5b11, 0x5b12, 0x5b29, 0x5b2b, 0x5b2c, 0x5b2d, 0x5b24, 0x5b25, 0x5b26, 0x5b27,
         0x5b28, 0x5b3c, 0x5b19, 0x5b3d, 0x5b23, 0x5b1e, 0x5b1f]
NAMES = 'scene lives energy shown score0 score1 score2 min tens sec tick passes passesH item item_time jump stride chase caught scroll events eventsH'.split()
FIELDS = 'flags type x w y h frame art artH dx dy dir timer item cool bits state - wait loops base script scriptH'.split()
SOUND, STARVED, CAUGHT, DONE = 0xeb45, 0xd740, 0xd784, 0xd652


def ours():
    src = [os.path.join(HERE, 'host.c'), os.path.join(ROOT, 'src', 'rules', 'rules.c')]
    out = os.path.join(ROOT, 'build', 'test', f'rules-{os.getpid()}.so')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    subprocess.check_call(['cc', '-DHOST', '-O1', '-Wall', '-shared', '-fPIC', '-I' + os.path.join(ROOT, 'src'), '-o', out] + src)
    lib = ctypes.CDLL(out)
    os.unlink(out)
    return lib


def play(scene, seed, L, energy, passes=1700):
    o = Original(True)
    o.start(scene)
    rng = random.Random(seed * 100 + scene)
    L.h_load(o.get(0, 65536))
    L.h_set(scene, 8, 3)
    L.rules_scene()
    o.set(0x5b3c, [0]); o.set(0xd917, [0xc8])
    things, state = (ctypes.c_uint8 * 512)(), (ctypes.c_uint8 * len(STATE))()
    keys = 0
    asked = (ctypes.c_uint16 * 16).in_dll(L, 'asked'); asks = ctypes.c_uint8.in_dll(L, 'asks')
    for n in range(passes):
        L.h_things(things); L.h_state(state)
        before, theirs = theirs if n else b'', o.get(0x6080, 512)
        for i in range(512):
            if things[i] != theirs[i] and i % 32 < 23 and i % 32 != 17:
                k = i // 32 * 32
                return n, f'thing {i // 32} {FIELDS[i % 32]}: {things[i]:02x}, the original has {theirs[i]:02x}\n   ours {bytes(things[k:k + 23]).hex(" ")}\n   orig {theirs[k:k + 23].hex(" ")}\n   last {before[k:k + 23].hex(" ")}'
        for i, a in enumerate(STATE):
            if state[i] != o.get(a):
                return n, f'{NAMES[i]}: {state[i]:02x}, the original has {o.get(a):02x}'
        if rng.random() < .15:
            keys = rng.choice([0, 1, 1, 2, 2, 4, 8, 9, 10, 16, 17, 18, 8])
        if keys & 16 and rng.random() < .5:
            keys &= 15
        noise = rng.randrange(256)
        if energy and n % 40 == 39:
            L.h_poke(0, energy); o.set(0x5b16, [energy])
        o.set(0x5b30, [1]); o.L.m_kempston(keys); o.L.m_random(noise); L.h_noise(noise)
        asks.value = 0
        r = L.rules_pass(keys)
        sounds = []
        while True:
            stop = o.run(PASS, SOUND, STARVED, CAUGHT, DONE)
            if stop != SOUND: break
            sounds.append(o.reg('hl'))
        end = {PASS: 0, STARVED: 1, CAUGHT: 2, DONE: 3}.get(stop, -1)
        if r != end: return n, f'the pass gives {r}, the original {end} ({stop:x})'
        if list(asked[:asks.value]) != sounds: return n, f'sounds {[hex(a) for a in asked[:asks.value]]}, the original has {[hex(a) for a in sounds]}'
        if r: return n, None if r else 'x'
    return passes, None


def meeting(L):
    """The scene after a run: the things alone, until the Coyote falls."""
    o = Original(True); o.start(1)
    L.h_load(o.get(0, 65536)); L.h_set(1, 8, 3); L.rules_scene(); L.rules_meeting()
    o.L.m_jump(0xd652)
    things = (ctypes.c_uint8 * 512)()
    for n in range(200):
        assert o.run(0xd6db, frames=300) == 0xd6db
        L.h_things(things); theirs = o.get(0x6080, 512)
        if not theirs[0x60] and not things[0x60]: return n, None
        for i in list(range(64, 128)):
            if things[i] != theirs[i] and i % 32 < 23 and i % 32 not in (14, 17):
                return n, f'thing {i // 32} {FIELDS[i % 32]}: {things[i]:02x}, the original has {theirs[i]:02x}'
        L.rules_things()
    return n, 'no end'


def main():
    p = argparse.ArgumentParser(); p.add_argument('scenes', nargs='*', type=int); p.add_argument('--seeds', type=int, default=6)
    a = p.parse_args(); L = ours(); bad = 0
    for scene in a.scenes or range(8):
        out = []
        for seed in range(a.seeds):
            n, e = play(scene, seed, L, [0, 0x20, 0x2f][seed % 3])
            out.append(str(n) if not e else f'{n}: {e}'); bad += bool(e)
        print(f'scene {scene}: passes', ', '.join(out), flush=True)
    if not a.scenes:
        n, e = meeting(L); print('after a run: passes', n, e or ''); bad += bool(e)
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
