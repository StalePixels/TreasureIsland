#!/usr/bin/env python3
"""Decodes every item of map.json to build/map/, and names the bytes that no item has."""
import json
import os
import sys

from PIL import Image

import orig

OUT = os.path.join(orig.TOP, 'build', 'map', 'items')
FIRST, OFFSET = 0x7148, 7193


def fail(text):
    sys.exit('map: ' + text)


def picture(name, rows, colours):
    path = os.path.join(OUT, name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.new('RGB', (len(rows[0]), len(rows)))
    im.putdata([colours[v] for r in rows for v in r])
    im.save(path)


def main():
    items = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json')))['items']
    by_id = {i['id']: i for i in items}
    if len(by_id) != len(items):
        fail('an id is there twice')
    owner = [None] * len(orig.TAPE)
    for i in items:
        for p in i['pieces']:
            a, n = p['offset'], p['length']
            if a < 0 or a + n > len(orig.TAPE):
                fail(i['id'] + ' is outside the file')
            if any(owner[a:a + n]):
                fail('%s and %s share bytes' % (i['id'], owner[a:a + n]))
            owner[a:a + n] = [i['id']] * n
    at = {}
    for i in items:
        o, n, kind = i['pieces'][0]['offset'], i['pieces'][0]['length'], i['kind']
        data = orig.TAPE[o:o + n]
        a = int(i.get('address', '0'), 16)
        if a and o >= OFFSET:
            at[a] = i
            if o != a - FIRST + OFFSET:
                fail(i['id'] + ': the address and the place do not agree')
        if kind == 'bitmap':
            if n != i['width_bytes'] * 24:
                fail(i['id'] + ' has another size')
            picture(i['id'], orig.bits(a, 3, 24), [(0, 0, 0), (255, 255, 255)])
        elif kind == 'block':
            p, cells = orig.block((a - orig.BLOCKS) // 144)
            picture(i['id'], p, orig.SPECTRUM)
        elif kind == 'screen':
            picture(i['id'], [[v & 7 for v in r] for r in orig.screen()], orig.SPECTRUM)
        elif kind == 'screen_third':
            rows = [[data[((y & 7) << 8 | (y & 56) << 2) + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(256)] for y in range(64)]
            picture(i['id'], rows, [(0, 0, 0), (255, 255, 255)])
        elif kind == 'fill' and len(set(data)) != 1:
            fail(i['id'] + ' is not one value')
        elif kind == 'text':
            path = os.path.join(OUT, i['id'] + '.txt')
            os.makedirs(os.path.dirname(path), exist_ok=True)
            open(path, 'w').write(''.join(chr(c) if 32 <= c < 127 else '.' for c in data))
        elif kind == 'map':
            for b in data:
                if b and 'block/%02d' % b not in by_id:
                    fail('%s has block %d' % (i['id'], b))
            if a and 'nothing' not in i['used_by']:
                n = int(i['id'][-2:])
                rows = [[0] * 256 for _ in range(192)]
                for r, line in enumerate(orig.room(n)):
                    for c, b in enumerate(line):
                        for y, q in enumerate(orig.block(b)[0]):
                            rows[32 * r + y][32 * c:32 * c + 32] = q
                picture(i['id'], rows, orig.SPECTRUM)
    # what the tables say of each room
    m = orig.MEM
    for n in range(64):
        kind = m[0xEC63 + n] & 7
        if kind:
            shape = (0xE4BE if kind == 6 else 0xDFEC + 72 * kind) + 72 * ((m[0xEBA3 + n] & 7) + 1 >> 1)
            if shape not in at or at[shape]['kind'] != 'bitmap':
                fail('the item of room %d has the picture 0x%04X' % (n + 5, shape))
    for a in (0xC3A6, 0xCCBA, 0xD144, 0xD4AE, 0xD818, 0xD822, 0xDCAC, 0xDCB6, 0xDCC0, 0xE65C, 0xE666, 0xE670, 0xE6AF, 0xE75E, 0xE768, 0xE772, 0xE77C, 0xE98E):
        shape = m[a + 6] | m[a + 7] << 8
        if shape not in at or at[shape]['kind'] != 'bitmap':
            fail('the thing at 0x%04X has the picture 0x%04X' % (a, shape))
    print(len(items), 'items')
    start = None
    for o in range(len(owner) + 1):
        free = o < len(owner) and owner[o] is None
        if free and start is None:
            start = o
        if not free and start is not None:
            print('no item: %d:%d, 0x%04X%s' % (start, o - start, start - OFFSET + FIRST, '' if any(orig.TAPE[start:o]) else ', all 0'))
            start = None


main()
