#!/usr/bin/env python3
"""Paints the 90 blocks of the map: art/block/NN.png.

A block is 32 x 32. The original has it as four columns of four cells, each with 8 bytes and
its attribute, so a PNG is a strip of 8 x 144 and each ninth row is an attribute. That row
stays as `masks.py png` makes it, black and white."""
from common import CLEAR, around, land, orig, save

SAND, GREEN = set((3, 13, 15, 56, 57, 58, 59)) | set(range(31, 51)), (12, 14, 55)
SEA = set((1, 4, 5, 6, 7, 8, 9, 10)) | set(range(31, 51))
TEXT = set(range(27, 31)) | set(range(51, 55)) | set(range(87, 91))
at = land.at


def open_ground(p, size):
    """The black pixels that are ground and not a line: those in a black square, and next to one."""
    free = [[p[y][x] == 0 for x in range(32)] for y in range(32)]
    out = [[False] * 32 for _ in range(32)]
    for y in range(1 - size, 32):
        for x in range(1 - size, 32):
            q = [(i, j) for j in range(y, y + size) for i in range(x, x + size) if 0 <= i < 32 and 0 <= j < 32]
            if all(free[j][i] for i, j in q):
                for i, j in q:
                    out[j][i] = True
    return out


def above(p, x, y, same):
    """How many pixels of the same kind are over this one, 8 at the most."""
    n = 0
    while y - n - 1 >= 0 and n < 8 and p[y - n - 1][x] == same:
        n += 1
    return 8 if y - n - 1 < 0 and n < 8 else n


def crest(p, x, y, c, whole):
    """Light on each ridge, darker below it."""
    n = above(p, x, y, c)
    edge = x > 0 and p[y][x - 1] != c
    if whole:                                   # the hill goes on in the block above
        return 7 - min(2 if n == 8 and y < 8 else n, 6) // 2
    return 6 - min(n, 7) * 3 // 5 + (1 if edge and n else 0)


def waves(x, y):
    """Flat water with short lines of light. It joins with itself on all sides."""
    row, col = y % 16, (x + (y // 16) * 11) % 32
    if row == 5 and col in range(3, 9) or row == 6 and col in (2, 9):
        return 3
    if row == 12 and col in range(18, 23):
        return 3
    return 2


def speck(x, y):
    return (x * 7 + y * 13 + x * y * 3) % 37


def pixel(n, p, cells, ground, x, y):
    c, sea = p[y][x], n in SEA
    if ground[y][x]:
        return CLEAR
    if n in TEXT:
        return at('text', {2: 1, 3: 1, 4: 2, 5: 3, 6: 5}.get(c, 0) + (y & 7 < 4)) if c else CLEAR
    if n in SAND:
        if c == 6:
            left = p[y][x - 1] if x else 6
            right = p[y][x + 1] if x < 31 else 6
            if n > 30 and left != 6 and right != 6:             # the hatching of the cliff
                return at('sand', 2)
            return at('sand', crest(p, x, y, 6, n == 3) if n < 31 else 5 + (speck(x, y) == 0) - (speck(x + 3, y) < 3))
        if c == 0:
            return at('sand', 1)
        if c == 1 and n in range(33, 51):
            left = p[y][x - 1] if x else 1
            right = p[y][x + 1] if x < 31 else 1
            if left == 6 and right == 6:
                return at('sand', 0)
    if sea:
        if c == 1:
            near = any(p[j][i] == 6 for i, j in around(x, y)) if n > 30 else 0
            far = any(p[j][i] == 6 for i, j in around(x, y, reach=3)) if n > 30 else 0
            return at('sea', 6 if near else 4 if far else waves(x, y))
        if c == 7:
            return at('sea', 6)
        if c == 0:
            return at('stone', 3 - min(above(p, x, y, 0), 6) // 3) if y > 0 else at('stone', 1)
        if c == 6:
            return at('wood', 5 - above(p, x, y, 6) // 2) if n in (8, 9) else at('gold', 5)
        return at('water', 5)
    if n in GREEN:
        return at('hill', crest(p, x, y, 4, n == 55)) if c else at('hill', 1)
    if n == 11:                                                 # palms
        if c == 4:
            return at('leaf', 5 - min(above(p, x, y, 4), 3) + (x & 1))
        if c == 6:
            return at('trunk', 5 if not (x and p[y][x - 1] == 6) else 3 - (y & 3 == 0))
        return at('leaf', 0)
    if n == 25:                                                 # a bush
        d = abs(x - 14) * 3 // 8 + y // 8
        return at('bush', 6 - d + (speck(x, y) & 3 == 0)) if c else at('bush', 1)
    if n == 24:
        if c == 5:
            return at('stone', 6 - (x + y) // 12 - (above(p, x, y, 5) > 5))
        return at('leaf', 4 if y & 2 else 3) if c == 4 else at('stone', 0)
    if n == 16:                                                 # mountains
        lit = not (x and p[y][x - 1] != 0) or (x and p[y][x - 1] == 0) or (x > 1 and p[y][x - 2] == 0)
        if c == 7:
            return at('snow', 4 if lit else 2 + (y & 3 == 0))
        return at('rock', (5 if lit else 3) - (y > 26)) if c == 3 else at('rock', 0)
    if n in (17, 18):                                           # the river
        if c == 5:
            top, low = above(p, x, y, 5), next((k for k in range(1, 9) if y + k > 31 or p[y + k][x] != 5), 9)
            return at('water', 5 if top < 1 else 1 if low < 2 else 3 if (x + 2 * y) % 16 < 11 else 4)
        if c == 7:
            return at('water', 6)
        return at('leaf', 4) if c == 4 else at('water', 1)
    if n in (19, 20):                                           # the stockade
        if c == 2:
            return at('red', 4 - (x & 1))
        if c == 5:
            return at('stone', 5)
        if c == 4:
            return at('hill', 5)
        if c == 6:
            return at('wood', 5 if y in (9, 10, 16, 17) else 4 - (y > 26))
        return at('wood', 1)
    if n in (21, 22):                                           # the shed
        if c == 5:
            return at('stone', 5 - (y > 24))
        if c == 2:
            return at('red', 5 - y // 8)
        return at('stone', 1) if x < 9 or x > 22 or n == 21 else at('red', 0)
    if n == 23:                                                 # the chest
        return at({2: 'red', 6: 'gold', 4: 'leaf'}.get(c, 'wood'), {2: 4 - above(p, x, y, 2) // 4, 6: 5 - speck(x, y) % 3, 4: 4}.get(c, 0))
    if n == 26:
        return at('bone', 6 - min(above(p, x, y, 7), 8) // 2) if c else at('bone', 0)
    if n == 60:                                                 # the sign
        return at({5: 'gold', 3: 'trunk'}.get(c, 'wood'), {5: 5, 3: 4 if x and p[y][x - 1] != 3 else 3}.get(c, 1))
    if n < 75:                                                  # the ship at the dock
        if c == 1:
            return at('sea', waves(x, y))
        if c == 6:
            return at('wood', 4 - (y % 8 == 7) + (above(p, x, y, 6) < 1))
        if c == 5:
            return at('water', 5) if n in (61, 62) else at('stone', 5)
        if c == 4:
            return at('hill', 4 - (y > 9))
        if c == 3:
            return at('trunk', 4)
        if c == 7:
            return at('sea', 6)
        return at('wood', 1) if n in (63, 64, 65, 67) else at('dark', 0)
    if n < 78:                                                  # barrels on the dock
        return at('red', 5 - (y % 10) // 3 - (x % 8 > 5)) if c else at('red', 0)
    if n in (78, 79, 80, 86):                                   # clouds
        if c == 7:
            return at('snow', 4 if above(p, x, y, 7) < 4 else 3)
        return at('sky', y // 8 + 1)
    if n < 84:                                                  # the side of the ship
        if c == 6:
            return at('gold' if n > 81 and y > 10 else 'wood', 4 - (y & 7 == 7) + (y & 7 == 0))
        if c == 1:
            return at('sea', waves(x, y) + 1) if n == 81 or y < 11 else at('stone', 3)
        if c == 2:
            return at('red', 5 - min(above(p, x, y, 2), 8) // 2)
        return at('wood', 0)
    if n == 84:
        return at('red', (1, 2, 3, 4, 5, 4, 3, 2)[x >> 2] - (y in (4, 5, 26, 27))) if c else at('red', 0)
    if n == 85:                                                 # a rat
        return at('stone', 5 - min(above(p, x, y, 5), 6) // 2) if c else at('stone', 0)
    return CLEAR


def shadow(q):
    """A hard shadow on the ground, to the right and below. Each block has only its own."""
    out = [r[:] for r in q]
    for y in range(32):
        for x in range(32):
            if q[y][x] == CLEAR and any(x >= d and y >= d and q[y - d][x - d] != CLEAR for d in (1, 2)):
                out[y][x] = at('shade', 0)
    return out


SOLID = {1, 3, 55, 78, 79, 80, 81, 82, 83, 86} | set(range(4, 11))
NO_SHADOW = TEXT | set(range(56, 60)) | set(range(61, 75)) | {17, 18, 25}


def paint(n):
    p, cells = orig.block(n)
    ground = open_ground(p, 2 if n in (19, 20, 26, 60, 11, 24, 23) else 3)
    if n in range(61, 75):
        ground = open_ground(p, 4)
    if n in SOLID:
        ground = [[False] * 32 for _ in range(32)]
    if n == 25:
        ground = [[not (p[y][x] or sum(p[j][i] != 0 for i, j in around(x, y)) > 3) for x in range(32)] for y in range(32)]
    q = [[pixel(n, p, cells, ground, x, y) for x in range(32)] for y in range(32)]
    return q if n in NO_SHADOW else shadow(q)


def strip(n, q):
    out = []
    for c in range(4):
        for r in range(4):
            out += [q[8 * r + y][8 * c:8 * c + 8] for y in range(8)]
            a = orig.MEM[orig.BLOCKS + 144 * n + 9 * (4 * c + r) + 8]
            out.append([255 if a >> (7 - i) & 1 else 0 for i in range(8)])
    return out


if __name__ == '__main__':
    for n in range(1, 91):
        save('block/%02d' % n, strip(n, paint(n)), land)
