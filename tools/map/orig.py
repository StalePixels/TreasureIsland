"""The original's memory, from the tape in original/, for all other tools."""
import os

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TAPE = open(os.path.join(TOP, 'original', 'Treasure Island (Sinclair).tzx'), 'rb').read()
MEM = bytearray(65536)
MEM[0x4000:0x5B00] = TAPE[216:7128]         # the loading screen
MEM[0x7148:0x7148 + 35250] = TAPE[7193:42443]
BLOCKS, MAPS, ROOMS = 0x7F70, 0xB5D3, 69
SPECTRUM = [(0, 0, 0), (0, 0, 215), (215, 0, 0), (215, 0, 215), (0, 215, 0), (0, 215, 215), (215, 215, 0), (215, 215, 215)]


def bits(address, w, h):
    """Rows of 0 and 1 of a plain picture, w bytes wide."""
    return [[MEM[address + y * w + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(8 * w)] for y in range(h)]


def block(n):
    """32 x 32 colours of the Spectrum, and the attribute of each of the 4 x 4 cells."""
    out, cells, a = [[0] * 32 for _ in range(32)], [[0] * 4 for _ in range(4)], BLOCKS + 144 * n
    for c in range(4):
        for r in range(4):
            attr = cells[r][c] = MEM[a + 8]
            for y in range(8):
                for x in range(8):
                    out[8 * r + y][8 * c + x] = attr & 7 if MEM[a + y] >> (7 - x) & 1 else attr >> 3 & 7
            a += 9
    return out, cells


def room(n):
    return [list(MEM[MAPS + 48 * n + 8 * r:MAPS + 48 * n + 8 * r + 8]) for r in range(6)]


def screen(address=0x4000):
    """256 x 192 colours of the Spectrum, with bright as 8 more."""
    out = []
    for y in range(192):
        o = address + ((y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2)
        row = []
        for x in range(256):
            a = MEM[address + 6144 + (y >> 3) * 32 + (x >> 3)]
            row.append((a & 7 if MEM[o + (x >> 3)] >> (7 - (x & 7)) & 1 else a >> 3 & 7) + (a >> 3 & 8))
        out.append(row)
    return out
