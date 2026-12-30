#!/usr/bin/env python3
"""Paints the ground under the blocks, all of it our own: gfx/own/ground.bin.

Tiles of 32 x 32. 0 to 31: grass and path. Bits 0 to 3 of the number say which corners are
path (top left, top right, bottom left, bottom right), bit 4 is another drawing of the same.
32 and 33 the stones of the dock, 34 and 35 the planks of the ship, 36 black.
After the tiles comes the plan: 49 rows of 65 corners, one byte each, 1 for path. The next
page has the digits of the last page and a per cent sign, 24 x 30 each."""
import math
import os
import random

from PIL import Image, ImageDraw

from common import TOP, gold, land

at = land.at
TILES = 37


def turn(corners, variant):
    r = random.Random(100 + variant * 16 + corners)
    out = [[0] * 32 for _ in range(32)]
    c = [corners >> i & 1 for i in range(4)]

    def path(x, y):
        fx, fy = x / 31, y / 31
        v = (c[0] * (1 - fx) + c[1] * fx) * (1 - fy) + (c[2] * (1 - fx) + c[3] * fx) * fy
        wave = .05 * math.sin(x * math.pi * 3 / 16) + .05 * math.sin(y * math.pi * 3 / 16 + 1)
        return v + wave > .5

    for y in range(32):
        for x in range(32):
            here = path(x, y)
            out[y][x] = at('path', 3) if here else at('grass', 2)
            if here and not path(x, max(0, y - 1)):
                out[y][x] = at('path', 1)                   # the grass is a little higher
            if not here and path(x, min(31, y + 1)):
                out[y][x] = at('grass', 4)
    for _ in range(9):
        x, y = r.randrange(3, 28), r.randrange(4, 29)
        if all(out[y + j][x + i] == at('grass', 2) for j in (-2, -1, 0, 1) for i in (-2, -1, 0, 1, 2)):
            for i, j, l in ((-1, -1, 4), (0, 0, 3), (1, -1, 4), (0, -1, 3), (-1, 0, 1), (1, 0, 1)):
                out[y + j][x + i] = at('grass', l)
        elif all(out[y + j][x + i] == at('path', 3) for j in (-1, 0, 1) for i in (-1, 0, 1, 2)):
            for i, j, l in ((0, 0, 5), (1, 0, 4), (0, 1, 1), (1, 1, 1)):
                out[y + j][x + i] = at('path', l)
    return out


def cobble(variant):
    out = [[at('cobble', 0)] * 32 for _ in range(32)]
    for row in range(4):
        for col in range(4):
            x0, y0, l = col * 8 + (row & 1) * 4, row * 8, 2 + ((col * 3 + row * 5 + variant * 2) % 7 == 0)
            for y in range(7):
                for x in range(7):
                    if (x in (0, 6)) and (y in (0, 6)):
                        continue
                    out[y0 + y][(x0 + x) % 32] = at('cobble', l + (y == 0) - (y == 6))
    return out


def plank(variant):
    out = []
    for y in range(32):
        row = []
        for x in range(32):
            joint = x == 12 and y >> 3 == (1 if variant else 3)
            row.append(at('plank', 0 if y & 7 == 7 or joint else 3 if y & 7 == 0 else 2 + ((x // 5 + y * 3 + (y >> 3) * 7) % 11 == 0) * -1))
        out.append(row)
    return out


def plan():
    r = random.Random(7)
    knots = [[r.random() for _ in range(18)] for _ in range(14)]
    out = []
    for y in range(49):
        for x in range(65):
            fx, fy = x / 4, y / 4
            i, j = int(fx), int(fy)
            a, b = fx - i, fy - j
            v = (knots[j][i] * (1 - a) + knots[j][i + 1] * a) * (1 - b) + (knots[j + 1][i] * (1 - a) + knots[j + 1][i + 1] * a) * b
            shore = min(x, 64 - x, y, 48 - y)
            out.append(1 if v > .55 or shore < 6 else 0)
    return bytes(out)


def bar(d, x0, y0, x1, y1):
    """A stroke with its corners off."""
    d.rectangle((x0 + 1, y0, x1 - 1, y1), 1)
    d.rectangle((x0, y0 + 1, x1, y1 - 1), 1)


def digits():
    """0 to 9 and a per cent sign, 24 x 30, with thick strokes and round corners as in the letters."""
    # the strokes of each: top, upper left, upper right, middle, lower left, lower right, bottom
    strokes = ['1110111', '', '1011101', '1011011', '0111010', '1101011', '1101111', '1010010', '1111111', '1111011']
    box = [(2, 2, 19, 7), (2, 2, 8, 15), (13, 2, 19, 15), (2, 11, 19, 16), (2, 12, 8, 26), (13, 12, 19, 26), (2, 21, 19, 26)]
    out = []
    for n in range(11):
        im = Image.new('1', (24, 30))
        d = ImageDraw.Draw(im)
        if n == 1:
            d.rectangle((8, 2, 14, 26), 1)
            d.rectangle((4, 6, 8, 10), 1)
            d.rectangle((3, 21, 19, 26), 1)
        elif n == 10:
            for x, y in ((2, 2), (12, 18)):
                bar(d, x, y, x + 8, y + 8)
                d.rectangle((x + 3, y + 3, x + 5, y + 5), 0)
            d.polygon(((16, 2), (20, 2), (7, 26), (3, 26)), 1)
        else:
            for on, b in zip(strokes[n], box):
                if on == '1':
                    bar(d, *b)
        rows = [[1 if im.getpixel((x, y)) else 0 for x in range(24)] for y in range(30)]
        out += [v for r in gold(rows) for v in r]
    return bytes(out)


def tiles():
    return [turn(i & 15, i >> 4) for i in range(32)] + [cobble(0), cobble(1), plank(0), plank(1), [[0] * 32 for _ in range(32)]]


if __name__ == '__main__':
    os.makedirs(os.path.join(TOP, 'gfx', 'own'), exist_ok=True)
    with open(os.path.join(TOP, 'gfx', 'own', 'ground.bin'), 'wb') as f:
        data = b''.join(bytes(r) for t in tiles() for r in t)
        p = plan()
        f.write(data + bytes(-len(data) % 8192) + p + bytes(-len(p) % 8192) + digits())
