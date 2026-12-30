#!/usr/bin/env python3
"""Writes gfx/pictures.json: the pictures of the original, and the pages that they have."""
import json
import os

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIRST, LENGTH, OFFSET = 0x7148, 35250, 7193
BLOCKS = 90
FIGURES = [                             # name, address, number, height
    ('jim', 0x79CD, 16, 24), ('armed', 0xC83A, 16, 24), ('guard', 0xD14E, 4, 24), ('guardb', 0xD4B8, 4, 24),
    ('cutlass', 0xD82C, 16, 24), ('walker', 0xDCCA, 8, 24), ('arm', 0xDF14, 4, 24), ('thing', 0xE034, 5, 24),
    ('sword', 0xE4BE, 1, 20), ('silver', 0xCCC4, 16, 24)]


def bitmap(name, address, w, h, colours):
    return {'id': name, 'region': 'game', 'address': '0x%04X' % address, 'kind': 'bitmap', 'width_bytes': w, 'height': h, 'sets': [colours]}


def tables():
    pictures = [bitmap('block/%02d' % n, 0x7F70 + 144 * n, 1, 144, 'land') for n in range(1, BLOCKS + 1)]
    for name, address, count, h in FIGURES:
        pictures += [bitmap('%s/%02d' % (name, i), address + 72 * i, 3, h, 'cast') for i in range(count)]
    pictures.append({'id': 'over/letters', 'region': 'game', 'address': '0x71CA', 'kind': 'screen', 'width_bytes': 32, 'height': 64, 'sets': ['land']})
    return {
        'regions': [{'name': 'game', 'page': 48, 'first': '0x%04X' % FIRST, 'pieces': [{'file': 1, 'offset': OFFSET, 'length': LENGTH}]}],
        'groups': [
            {'name': 'land', 'region': 'game', 'page': 54, 'pages': 15, 'pictures': ['block', 'over']},
            {'name': 'cast', 'region': 'game', 'page': 70, 'pages': 7, 'pictures': [f[0] for f in FIGURES]}],
        'sets': [{'name': 'land', 'first': 0, 'count': 256}, {'name': 'cast', 'first': 0, 'count': 256}],
        'pictures': pictures, 'data': []}


if __name__ == '__main__':
    with open(os.path.join(TOP, 'gfx', 'pictures.json'), 'w') as f:
        json.dump(tables(), f, indent=1)
        f.write('\n')
