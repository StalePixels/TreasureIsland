"""The palettes, and what the programs that paint have in common."""
import os
import sys

from PIL import Image

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'tools', 'map'))
import orig  # noqa: E402

CLEAR = 227


class Palette:
    """Ramps from dark to light. A colour is three digits, 0 to 7, for red, green and blue."""

    def __init__(self):
        self.colours, self.ramps, self.free = ['000'] * 256, {}, 1
        self.colours[CLEAR], self.colours[255] = '707', '777'

    def ramp(self, name, text, first=None):
        c = text.split()
        first = self.free if first is None else first
        if first <= CLEAR < first + len(c):
            first = CLEAR + 1
        self.free = max(self.free, first + len(c))
        assert self.free <= 255
        self.colours[first:first + len(c)] = c
        self.ramps[name] = (first, len(c))

    def at(self, name, level):
        first, n = self.ramps[name]
        return first + max(0, min(n - 1, int(level)))

    def rgb(self):
        out = []
        for c in self.colours:
            out += [int(d) * 255 // 7 for d in c]
        return out


land = Palette()
land.ramp('sand', '210 320 420 531 642 752 763 774')
land.ramp('hill', '010 020 030 131 241 352 463 574')
land.ramp('leaf', '010 021 031 042 152 263 374')
land.ramp('bush', '010 020 120 130 240 350 461')
land.ramp('trunk', '110 210 320 431 542 653')
land.ramp('stone', '111 222 223 334 445 556 667')
land.ramp('water', '013 024 035 146 257 367 577')
land.ramp('sea', '002 012 013 025 136 257 477')
land.ramp('rock', '101 212 213 324 435 546')
land.ramp('snow', '334 446 557 667 777')
land.ramp('bone', '221 332 443 554 665 776 777')
land.ramp('wood', '100 210 311 421 532 643')
land.ramp('red', '100 200 300 410 520 631')
land.ramp('gold', '210 320 430 540 650 762 774')
land.ramp('dark', '001 111 112 122 223')
land.ramp('grass', '010 020 120 121 131 231')
land.ramp('path', '210 310 321 421 431 432')
land.ramp('cobble', '011 111 112 122 222 223')
land.ramp('plank', '100 210 210 310 321')
land.ramp('sky', '137 147 247 257 367 477')
land.ramp('text', '520 630 740 751 762 774')
land.ramp('shade', '010 110')

cast = Palette()
cast.ramp('black', '000 001 111')
cast.ramp('hair', '210 310 421 532')
cast.ramp('skin', '310 421 532 643 754 765')
cast.ramp('shirt', '224 335 446 667 777')
cast.ramp('stripe', '200 300 511')
cast.ramp('blue', '001 012 013 024 136')
cast.ramp('steel', '223 334 445 556 667 777')
cast.ramp('gold', '320 430 540 651 762 774')
cast.ramp('green', '010 020 031 142 253 364')
cast.ramp('plum', '101 202 213 314 426 537')
cast.ramp('bone', '221 332 443 554 665 776')
cast.ramp('wood', '100 210 310 421 532 643')
cast.ramp('cheese', '420 530 640 751 762 773')
cast.ramp('coat', '200 300 411 522')
# three cloaks, 16 apart: the sprite's palette offset takes one after the other
cast.ramp('cloak', '010 021 032 143 254 376', 96)
cast.ramp('cloak1', '012 013 124 235 346 467', 112)
cast.ramp('cloak2', '210 320 431 541 652 763', 128)
for _i in range(3):
    cast.ramp('face%d' % _i, '310 421 643 754', 102 + 16 * _i)
    cast.ramp('stick%d' % _i, '210 421 643', 106 + 16 * _i)
    cast.ramp('ink%d' % _i, '000', 109 + 16 * _i)


def save(name, rows, palette):
    """Rows of indexes to art/<name>.png."""
    path = os.path.join(TOP, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('P', (len(rows[0]), len(rows)))
    im.putpalette(palette.rgb())
    im.putdata([v for r in rows for v in r])
    im.save(path)


def gold(on):
    """Rows of 0 and 1 as letters of gold: light at the top, with a dark outline and a shadow."""
    h, w = len(on), len(on[0])
    used = [y for y in range(h) if any(on[y])]
    top, size = used[0], len(used)

    def at(x, y):
        return 0 <= x < w and 0 <= y < h and on[y][x]

    q = [[CLEAR] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            if on[y][x]:
                edge = not at(x, y - 1) or not at(x - 1, y)
                foot = not at(x, y + 1) or not at(x + 1, y)
                q[y][x] = land.at('gold', 6 if edge else 1 if foot else 5 - (y - top) * 3 // size)
            elif any(at(x + i, y + j) for i in (-1, 0, 1) for j in (-1, 0, 1)) or at(x - 2, y - 2) or at(x - 3, y - 3):
                q[y][x] = land.at('red', 0)
    return q


def around(x, y, w=32, h=32, reach=1):
    for dy in range(-reach, reach + 1):
        for dx in range(-reach, reach + 1):
            if (dx or dy) and 0 <= x + dx < w and 0 <= y + dy < h:
                yield x + dx, y + dy
