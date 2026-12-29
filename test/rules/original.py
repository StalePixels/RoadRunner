"""The original game, from original/ROADRUNN.TAP, in the machine of machine.c."""
import ctypes, os, subprocess, sys, tempfile, zlib, struct
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE))
KEYS = {}
for half, row in enumerate(('^ZXCV', 'ASDFG', 'QWERT', '12345', '09876', 'POIUY', '~LKJH', ' $MNB')):
    for bit, key in enumerate(row): KEYS[key] = (half, 1 << bit)
PASS = 0xd608
def library():
    src = [os.path.join(HERE, 'machine.c'), os.path.join(HERE, 'z80', 'z80.c')]
    out = os.path.join(ROOT, 'build', 'test', 'machine.so'); os.makedirs(os.path.dirname(out), exist_ok=True)
    if not os.path.exists(out) or any(os.path.getmtime(s) > os.path.getmtime(out) for s in src):
        tmp = f'{out}.{os.getpid()}'
        subprocess.check_call(['cc', '-O2', '-shared', '-fPIC', '-o', tmp] + src); os.replace(tmp, out)
    return ctypes.CDLL(out)
class Original:
    """One machine for each process: machine.c has one state."""
    def __init__(self, k128=False):
        L = self.L = library()
        L.m_ram.restype = L.m_bank3.restype = L.m_keys.restype = L.m_ay.restype = ctypes.POINTER(ctypes.c_uint8)
        L.m_beeps.restype = ctypes.POINTER(ctypes.c_uint32); L.m_cycles.restype = ctypes.c_ulong
        L.m_run.argtypes = [ctypes.POINTER(ctypes.c_uint16), ctypes.c_int, ctypes.c_ulong, ctypes.c_int]
        L.m_init(); self.frame = 70908 if k128 else 69888
        tape = open(os.path.join(ROOT, 'original', 'ROADRUNN.TAP'), 'rb').read()
        self.ram = L.m_ram(); self.set(0x4000, tape[797:797 + 45736])
        self.set(0x5b38, bytes([k128]))
        if k128: ctypes.memmove(L.m_bank3(), tape[46537:46537 + 3774], 3774)
        rom = os.environ.get('RR_ROM48')
        if rom: ctypes.memmove(self.ram, open(rom, 'rb').read(), 16384)
        L.m_jump(0xf040)
    def set(self, a, data): ctypes.memmove(ctypes.addressof(self.ram.contents) + a, bytes(data), len(data))
    def get(self, a, n=None): return self.ram[a] if n is None else ctypes.string_at(ctypes.addressof(self.ram.contents) + a, n)
    def word(self, a): return self.ram[a] | self.ram[a + 1] << 8
    def keys(self, names=''):
        k = self.L.m_keys()
        for i in range(8): k[i] = 0
        for n in names: k[KEYS[n][0]] |= KEYS[n][1]
    def run(self, *stops, frames=500):
        s = (ctypes.c_uint16 * max(1, len(stops)))(*stops)
        return self.L.m_run(s, len(stops), frames * self.frame, self.frame)
    def reg(self, name): return self.L.m_reg(('pc', 'sp', 'ix', 'a', 'hl', 'de', 'bc', 'iff', 'cf', 'halt').index(name))
    def screen(self, path, scale=2):
        from PIL import Image
        d = self.get(0x4000, 6912); im = Image.new('RGB', (256, 192)); px = im.load()
        for y in range(192):
            for x in range(256):
                o = (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x >> 3
                a = d[6144 + (y >> 3) * 32 + (x >> 3)]; c = a & 7 if d[o] >> (7 - x % 8) & 1 else a >> 3 & 7; v = 255 if a & 64 else 205
                px[x, y] = ((c >> 1 & 1) * v, (c >> 2 & 1) * v, (c & 1) * v)
        im.resize((256 * scale, 192 * scale), 0).save(path); return im
    def start(self, level=0):
        """From the title to the first pass of a level (0 to 7)."""
        self.run(0xf062, frames=20)
        self.L.m_kempston(0)
        self.set(0x5b2e, self.get(0xf028, 8))
        self.L.m_jump(0xd42e); assert self.run(0xd4b9 if False else 0xd446) == 0xd446
        self.set(0x5b13, bytes([level])); self.L.m_jump(0xd4b9)
        fire = self.get(0x5b35)
        half, bit = 7 - (fire >> 3), 0
        r = self.run(0xd5a4); assert r == 0xd5a4, r
        self.L.m_jump(0xd5ab); r = self.run(PASS); assert r == PASS, hex(r)
