#!/usr/bin/env python3
"""Paints the loading screen and the letters of the last page."""
import os

from PIL import Image

from common import TOP, Palette, around, gold, land, orig, save

page = Palette()
page.ramp('sky', '257 257 367 367 467 467 477 567 577 677')
page.ramp('cloud', '667 777')
page.ramp('sea', '013 014 025 036 146 257 477')
page.ramp('leaf', '010 020 031 041 152 263 374')
page.ramp('trunk', '110 210 320 431 542 653 764')
page.ramp('earth', '100 110 210 211 311 321')
page.ramp('moss', '010 020 120 230')
page.ramp('coat', '001 002 013 014 125 236')
page.ramp('trim', '430 540 651 763')
page.ramp('skin', '310 421 532 643 754 765')
page.ramp('hair', '110 211 322')
page.ramp('shirt', '431 542 653 764 775')
page.ramp('plum', '101 202 303 414 525')
page.ramp('wood', '100 210 310 420 531 642')
page.ramp('red', '200 400 610 631')
page.ramp('gold', '320 430 540 650 762 774')
page.ramp('gem', '033 145 366 677')
page.ramp('ink', '000')
at = page.at


def up(p, x, y, n):
    """The pixels of the same colour over this one, up to n."""
    k = 0
    while k < n and y - k - 1 >= 0 and p[y - k - 1][x] == p[y][x]:
        k += 1
    return k


def spread(p, start, same):
    seen, todo = set(), start
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < 256 and 0 <= y < 192) or not same(p[y][x] & 7):
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def thick(p, x, y):
    """In a black square of 4 x 4, so not a line."""
    return any(all(0 <= i < 256 and 0 <= j < 192 and not p[j][i] & 7 for j in range(b, b + 4) for i in range(a, a + 4))
               for b in range(y - 3, y + 1) for a in range(x - 3, x + 1))


SKY = spread(orig.screen(), [(30, 0), (140, 60), (255, 40), (60, 60), (100, 20), (250, 90), (130, 90)], lambda c: c == 5)


def pixel(p, x, y):
    c = p[y][x] & 7
    lit = x == 0 or p[y][x - 1] & 7 != c
    low = x == 255 or p[y][x + 1] & 7 != c
    side = lit - low
    man = 44 <= x < 132 and y >= 28
    if (x, y) in SKY or c == 5 and y < 96 and not (56 <= x < 128 and y > 60):
        return at('sky', y // 10)
    if c == 7:
        if y < 48 and x > 104:
            return at('cloud', 1)
        if man and y < 66:
            return at('skin', 4 + side - (x < 76))
        return at('sea', 6)
    if c == 4:
        return at('wood', 1 + (y & 1)) if y > 168 else at('leaf', 4 + side - (up(p, x, y, 6) > 4))
    if y > 125 and x > 132 and c in (2, 5, 6):          # the chest
        if c == 2:
            return at('wood', 4 - (up(p, x, y, 40) > 24) + (y % 16 == 0))
        if c == 6:
            return at('gold', 4 - (y > 160) + side)
        return at('gem', (x * 5 + y * 3) % 4)
    if c == 6:
        if x < 80 and y > 50 and not (x > 47 and y < 160):
            n = 0
            while n < 12 and x - n > 0 and p[y][x - n - 1] & 7 == 6:
                n += 1
            return at('trunk', 6 - n // 3)
        if man and 62 < y < 96 and 78 < x < 106:
            return at('shirt', 3 + side)
        return at('gold', 3 + side)
    if c == 2:
        if man and y > 140:
            return at('wood', 4 + side)
        if x < 120:
            return at('red', 2 + side)
        return at('wood', 2 + (y < 60))
    if c == 3:
        return at('plum', 3 + side - (x > 98)) if man else at('sea', 1)
    if c == 5:
        return at('trim', 2 + side)
    if c == 1:
        if man:
            return at('coat', 3 + side - (up(p, x, y, 9) > 7))
        return at('sea', 3 - (y - 96) // 16 if y >= 96 else 3)
    # black: lines, the hat, and the ground
    if not thick(p, x, y):
        return at('ink', 0)
    if man and y < 60:
        return at('hair', 0)
    if y < 60 and x > 120:
        return at('ink', 0)
    return at('earth', 3 - y // 80 + ((x * 7 + y * 11 + x * y) % 61 == 0))


def letters():
    a, out = 0x71CA, []
    for y in range(64):
        o = a + ((y & 7) << 8 | (y & 56) << 2)
        out.append([orig.MEM[o + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(256)])
    return gold(out)


if __name__ == '__main__':
    p = orig.screen()
    q = [[pixel(p, x, y) for x in range(256)] for y in range(192)]
    save('loading/screen', q, page)
    save('over/letters', letters(), land)
    im = Image.new('RGB', (1024, 400))
    im.paste(Image.open(os.path.join(TOP, 'art/loading/screen.png')).convert('RGB').resize((512, 384), 0), (0, 0))
    a = Image.new('RGB', (256, 192))
    a.putdata([orig.SPECTRUM[v & 7] for r in p for v in r])
    im.paste(a.resize((512, 384), 0), (512, 0))
    im.save(os.path.join(TOP, 'build', 'screens.png'))
