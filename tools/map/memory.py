"""The memory of the original after its load, from original/ROADRUNN.TAP.

The tape's fourth block goes to 0x4000: the loading screen, and then the game
from 0x5B00 on. The fifth goes to bank 3 of a 128K, at 0xC000. Nothing is
packed or moved. Every address has one offset in the file.
"""
import os
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = os.path.join(ROOT, 'original', 'ROADRUNN.TAP')
MAIN, MAIN_AT, MAIN_LEN = 0x4000, 797, 45736
BANK3, BANK3_AT, BANK3_LEN = 0xC000, 46537, 3774

def tape():
    with open(TAPE, 'rb') as f:
        return f.read()

def memory():
    m = bytearray(65536)
    m[MAIN:MAIN + MAIN_LEN] = tape()[MAIN_AT:MAIN_AT + MAIN_LEN]
    return m

def bank3():
    return tape()[BANK3_AT:BANK3_AT + BANK3_LEN]

def offset(address, bank=0):
    """The place in the file of an address."""
    return address - BANK3 + BANK3_AT if bank == 3 else address - MAIN + MAIN_AT

def word(m, a):
    return m[a] | m[a + 1] << 8

def snake(m, a, columns, rows, masked=True):
    """A picture with rows that go right and left in turn. Returns rows of
    pixels: 0 a clear bit, 1 a set bit, None where the original shows what is
    behind."""
    step, out = 2 if masked else 1, []
    for y in range(rows):
        line = []
        for c in range(columns):
            k = a + (y * columns + (columns - 1 - c if y & 1 else c)) * step
            keep, data = (m[k], m[k + 1]) if masked else (0, m[k])
            for b in range(7, -1, -1):
                on = data >> b & 1
                line.append(1 if on else None if keep >> b & 1 else 0)
        out.append(line)
    return out

def tile(m, n):
    """Tile n, 16 rows of 16 bits, and its four attributes from the top left."""
    g, a = 0x6300 + n * 32, 0x6BE0 + n * 4
    return [[m[g + y * 2 + x // 8] >> (7 - x % 8) & 1 for x in range(16)] for y in range(16)], tuple(m[a:a + 4])
