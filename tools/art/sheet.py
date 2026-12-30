#!/usr/bin/env python3
"""sheet.py blocks | rooms [N ...] | figures: puts our pictures beside the original's, in build/."""
import os
import sys

from PIL import Image

import blocks
import ground
from common import CLEAR, TOP, land, orig

RGB = [tuple(land.rgb()[3 * i:3 * i + 3]) for i in range(256)]


def room(n, t=ground.tiles(), plan=ground.plan(), done={}):
    im = Image.new('RGB', (256, 192))
    for r in range(6):
        for c in range(8):
            b = orig.room(n)[r][c]
            q = done.setdefault(b, blocks.paint(b)) if b else [[CLEAR] * 32] * 32
            if n == 3:
                g = 32 + (r + c & 1)
            elif n == 4:
                g = 34 + (c & 1)
            elif n < 5:
                g = 36
            else:
                x, y = (n - 5) % 8 * 8 + c, (7 - (n - 5) // 8) * 6 + r
                g = sum(plan[65 * (y + (i >> 1)) + x + (i & 1)] << i for i in range(4)) | (x * 5 + y * 3 & 1) << 4
            for y in range(32):
                for x in range(32):
                    v = q[y][x]
                    im.putpixel((32 * c + x, 32 * r + y), RGB[t[g][y][x] if v == CLEAR else v])
    return im


def main():
    what, more = sys.argv[1], [int(a) for a in sys.argv[2:]]
    out = os.path.join(TOP, 'build', what + '.png')
    if what == 'rooms':
        cols = 2 if len(more) > 1 else 1
        im = Image.new('RGB', (520 * cols, 390 * ((len(more) + cols - 1) // cols)))
        for i, n in enumerate(more):
            im.paste(room(n).resize((512, 384), 0), (520 * (i % cols), 390 * (i // cols)))
    else:
        im = Image.new('RGB', (10 * 200, 9 * 100), (90, 90, 90))
        for n in range(1, 91):
            p, x, y = orig.block(n)[0], (n - 1) % 10 * 200, (n - 1) // 10 * 100
            a, b = Image.new('RGB', (32, 32)), Image.new('RGB', (32, 32))
            a.putdata([orig.SPECTRUM[v] for r in p for v in r])
            b.putdata([(60, 90, 30) if v == CLEAR else RGB[v] for r in blocks.paint(n) for v in r])
            im.paste(a.resize((96, 96), 0), (x, y))
            im.paste(b.resize((96, 96), 0), (x + 98, y))
    im.save(out)


main()
