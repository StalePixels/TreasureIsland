#!/usr/bin/env python3
"""Paints everything that is a sprite, over the original's pictures: art/<group>/NN.png."""
import os
import sys

from PIL import Image

from common import CLEAR, TOP, around, cast, orig, save

sys.path.insert(0, os.path.join(TOP, 'tools'))
from tables import FIGURES  # noqa: E402

at = cast.at
W = 24


def get(name, i):
    _, address, _, h = next(f for f in FIGURES if f[0] == name)
    b = orig.bits(address + 72 * i, 3, h)
    return b + [[0] * W for _ in range(24 - h)]


def checked(b, x, y):
    """In a pattern of single pixels, as the hair and the shirt of Jim have it."""
    if not 0 < x < W - 1 or not 0 < y < 23:
        near = [(i, j) for i, j in around(x, y, W, 24)]
    else:
        near = [(x - 1, y - 1), (x + 1, y - 1), (x - 1, y + 1), (x + 1, y + 1), (x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)]
    side = [b[j][i] for i, j in near if i == x or j == y]
    diag = [b[j][i] for i, j in near if i != x and j != y]
    if b[y][x]:
        return sum(side) <= 1 and sum(diag) >= 2
    return sum(side) >= 3 and sum(diag) <= 2


def body(b):
    """The pixels of a figure, with the holes in it: what no path from the edge reaches."""
    out, todo = [[True] * W for _ in range(24)], [(x, y) for y in range(24) for x in range(W) if x in (0, W - 1) or y in (0, 23)]
    while todo:
        x, y = todo.pop()
        if not out[y][x] or b[y][x]:
            continue
        out[y][x] = False
        todo += [(i, j) for i, j in around(x, y, W, 24) if i == x or j == y]
    return out


def outline(q, index):
    out = [r[:] for r in q]
    for y in range(24):
        for x in range(W):
            if q[y][x] == CLEAR and any(q[j][i] != CLEAR for i, j in around(x, y, W, 24) if i == x or j == y):
                out[y][x] = index
    return out


def light(b, x, y):
    """1 at the left and upper edges, -1 at the right and lower ones."""
    left = x == 0 or not b[y][x - 1]
    right = x == W - 1 or not b[y][x + 1]
    return left - right


def jim(i, armed):
    b, plain = get('armed' if armed else 'jim', i), get('jim', i)
    s = body(b)
    q = [[CLEAR] * W for _ in range(24)]
    rows = [y for y in range(24) if any(plain[y])]
    top = rows[0]
    up = i in range(8, 12)
    for y in range(24):
        for x in range(W):
            if not s[y][x]:
                continue
            l, r = light(s, x, y), y - top
            if armed and b[y][x] and not any(plain[j][k] for k, j in [(x, y)] + list(around(x, y, W, 24))):
                q[y][x] = at('steel', 4 + l)
            elif r < 5 and (checked(b, x, y) or up):
                q[y][x] = at('hair', 2 + l)
            elif r < 7:
                q[y][x] = at('hair', 1 + l) if up and r < 6 else at('skin', 4 + l)
            elif r < 15 and any(checked(b, k, j) for k, j in [(x, y)] + list(around(x, y, W, 24)) if abs(k - x) + abs(j - y) < 2):
                q[y][x] = at('stripe', 1 + l) if r % 3 == 2 else at('shirt', 3 + l)
            elif r < 14:
                q[y][x] = at('skin', 4 + l)
            elif r < 21:
                q[y][x] = at('blue', 3 + l)
            else:
                q[y][x] = at('black', 2) if l <= 0 else at('hair', 1)
    if i in range(12, 16):                              # he looks at us: the eyes
        xs = [x for x in range(W) if q[top + 5][x] != CLEAR and plain[top + 5][x]]
        if len(xs) >= 4:
            mid = (xs[0] + xs[-1]) // 2
            q[top + 5][mid - 1] = q[top + 5][mid + 1] = at('black', 0)
    return outline(q, at('black', 0))


def guard(name, i):
    b, s = get(name, i), None
    s = body(b)
    cloth = 'green' if name == 'guard' else 'plum'
    q = [[CLEAR] * W for _ in range(24)]
    for y in range(24):
        for x in range(W):
            if not s[y][x]:
                continue
            l, line = light(s, x, y), not b[y][x]
            if y < 5:
                q[y][x] = at('coat', 2 + l - line)
            elif y < 9:
                q[y][x] = at('black', 1) if line else at('skin', 4 + l)
            elif y < 17:
                q[y][x] = at(cloth, 1) if line else at(cloth, 4 + l)
            else:
                q[y][x] = at('blue', 0) if line else at('wood', 4 + l)
            if b[y][x] and 6 <= y < 18 and (x < 5 or x > 18):
                q[y][x] = at('skin', 4 + l) if 10 < y < 13 else at('steel', 4 + l)
    return outline(q, at('black', 0))


def walker(i):
    """A cloaked man with a stick. The other two men have the same picture and another cloak."""
    b = get('walker', i)
    s = body(b)
    q = [[CLEAR] * W for _ in range(24)]
    for y in range(24):
        xs = [x for x in range(W) if s[y][x]]
        for x in xs:
            l, line = light(s, x, y), b[y][x]
            q[y][x] = at('cloak', (5 if y < 8 else 4) if line else 2 + l)
            facing_left = i < 4
            front = x < 10 if facing_left else x > 13
            if 4 <= y < 8 and front:
                q[y][x] = at('face0', 3 if line else 1)
            if line and y > 7 and (x < 6 if facing_left else x > 17):
                q[y][x] = at('stick0', 2)
    return outline(q, at('ink0', 0))


def blade(b, hilt):
    s = body(b)
    q = [[CLEAR] * W for _ in range(24)]
    for y in range(24):
        for x in range(W):
            if s[y][x]:
                top = y == 0 or not s[y - 1][x]
                q[y][x] = at('gold', 5 if top else 3) if hilt(x, y) else at('steel', 5 if top else 3)
    return outline(q, at('black', 0))


def cutlass(i):
    b = get('cutlass', i)
    pts = [(x, y) for y in range(24) for x in range(W) if b[y][x]]
    x0, x1 = min(p[0] for p in pts), max(p[0] for p in pts)
    y0, y1 = min(p[1] for p in pts), max(p[1] for p in pts)
    # the hilt is behind: right when it flies left, then left, then below, then above
    hilt = (lambda x, y: x > x1 - 6, lambda x, y: x < x0 + 6, lambda x, y: y > y1 - 8, lambda x, y: y < y0 + 8)[i >> 2]
    return blade(b, hilt)


def arm(i):
    b = get('arm', i)
    s = body(b)
    q = [[CLEAR] * W for _ in range(24)]
    for y in range(24):
        for x in range(W):
            if s[y][x]:
                q[y][x] = at('skin', 4 + light(s, x, y) - (y > 19)) if b[y][x] else at('blue', 2)
    return outline(q, at('black', 0))


def thing(i):
    b = get('thing', i)
    s = body(b)
    q = [[CLEAR] * W for _ in range(24)]
    for y in range(24):
        for x in range(W):
            if not s[y][x]:
                continue
            l, on = light(s, x, y), b[y][x]
            top = y == 0 or not s[y - 1][x]
            if i == 0:
                q[y][x] = at('cheese', (5 if top else 4 if y < 8 else 3) if on else 1)
            elif i == 1:
                q[y][x] = at('bone', 4 + l) if on else at('black', 1)
            elif i == 2:
                q[y][x] = at('coat', 3 - (abs(y - 9) > 3) - (abs(y - 9) > 7)) if on else at('gold', 4)
            elif i == 3:
                q[y][x] = at('steel', 4 + l) if y > 13 and x < 11 else at('wood', 4 + l)
            else:
                q[y][x] = at('gold', 5 if top else 3 + l) if on else at('gold', 0)
    return outline(q, at('black', 0))


def sword():
    b = get('sword', 0)
    b = [[1 - v for v in r] if y < 20 else r for y, r in enumerate(b)]
    return blade(b, lambda x, y: x > 16)[:20]


def silver(i):
    b = get('silver', i)
    s = body(b)
    q = [[CLEAR] * W for _ in range(24)]
    for y in range(24):
        for x in range(W):
            if not s[y][x]:
                continue
            l, line = light(s, x, y), not b[y][x]
            if y < 4:
                q[y][x] = at('black', 2) if not line else at('gold', 3)
            elif y < 8:
                q[y][x] = at('black', 0) if line else at('skin', 4 + l)
            elif y < 17:
                q[y][x] = at('gold', 4) if line else at('blue', 3 + l)
            else:
                q[y][x] = at('wood', 1) if line else at('wood', 4 + l) if sum(s[y]) < 6 else at('coat', 2 + l)
    return outline(q, at('black', 0))


PAINT = {'jim': lambda i: jim(i, False), 'armed': lambda i: jim(i, True), 'guard': lambda i: guard('guard', i),
         'guardb': lambda i: guard('guardb', i), 'cutlass': cutlass, 'walker': walker, 'arm': arm, 'thing': thing,
         'sword': lambda i: sword(), 'silver': silver}


def sheet():
    rgb = [tuple(cast.rgb()[3 * i:3 * i + 3]) for i in range(256)]
    im = Image.new('RGB', (16 * 100, 10 * 100), (40, 40, 40))
    for r, (name, _, count, h) in enumerate(FIGURES):
        for i in range(count):
            q = PAINT[name](i)
            t = Image.new('RGB', (24, len(q)))
            t.putdata([(73, 109, 36) if v == CLEAR and i & 1 else (146, 73, 36) if v == CLEAR else rgb[v] for row in q for v in row])
            im.paste(t.resize((96, 4 * len(q)), 0), (i * 100, r * 100))
    im.save(os.path.join(TOP, 'build', 'figures.png'))


if __name__ == '__main__':
    for name, _, count, _h in FIGURES:
        for i in range(count):
            save('%s/%02d' % (name, i), PAINT[name](i), cast)
    sheet()
