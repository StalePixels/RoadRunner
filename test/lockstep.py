#!/usr/bin/env python3
"""The rules as zsdcc compiles them, on the Next, against the same rules on this
computer. lockstep.py LOG ...  The logs are from next.sh with test/lockstep.lua."""
import ctypes, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'rules'))
from original import Original
from rules import ours, FIELDS, NAMES, STATE
SIZE = 22                               # thing_t on the Z80
def unpack(raw):
    """The Next's things in the original's layout, as h_things gives them."""
    out = bytearray(512)
    for i in range(16):
        t = raw[i * SIZE:(i + 1) * SIZE]
        out[i * 32:i * 32 + 17] = t[:17]
        out[i * 32 + 18:i * 32 + 23] = t[17:22]
    return bytes(out)
L = ours(); o = Original(True); o.start(0); L.h_load(o.get(0, 65536)); bad = 0
for path in sys.argv[1:]:
    n, err = 0, None
    things = (ctypes.c_uint8 * 512)()
    state = (ctypes.c_uint8 * len(STATE))()
    for line in open(path):
        w = line.split()
        if w[0] == 'SCENE':
            L.h_set(int(w[1]), int(w[2]), int(w[3])); L.h_poke(1, int(w[4])); L.rules_scene(); n = 0; first = w[1]
        elif w[0] == 'PASS':
            n += 1
            if int(w[1]) != n: err = f'pass {w[1]} after {n - 1}: the test missed one'; break
            L.h_noise(int(w[2])); L.rules_pass(int(w[3])); L.h_things(things)
            theirs = unpack(bytes.fromhex(w[4]))
            for i in range(512):
                if things[i] != theirs[i]:
                    err = f'scene {first} pass {n}, thing {i // 32} {FIELDS[i % 32]}: {theirs[i]:02x} on the Next, {things[i]:02x} here'; break
            L.h_state(state)
            if not err and [state[2], *state[4:7]] != list(bytes.fromhex(w[5])): err = f'pass {n}: energy and score {w[5]}, here {bytes([state[2], *state[4:7]]).hex()}'
            if err: break
        elif w[0] == 'ERR': err = line
    print(os.path.basename(os.path.dirname(path)) or path, err or f'{n} passes equal'); bad += bool(err) or not n
sys.exit(bad > 0)
