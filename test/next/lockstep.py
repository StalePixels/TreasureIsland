#!/usr/bin/env python3
"""lockstep.py [SEED ...]: the rules on the emulated Next against the same rules on this
computer, which test/rules compares with the original. The keys are random. Jim comes into
many rooms by an edge, often with a cutlass."""
import concurrent.futures
import random
import subprocess
import sys

from next import OUT, TAPE, TOP, run


def plan(seed):
    r = random.Random(seed)
    p = [(95, 0, -1, -1, -1, 0), (5, 1, -1, 184, 156, 1), (r.randrange(9), 8, -1, -1, -1, -1)]
    p += [(40, 0, -1, -1, -1, -1), (30, 24, -1, 208, -1, 0)]
    for _ in range(60):
        room = r.choice([n for n in range(5, 69) if (n - 5) % 8 != 7])
        p.append((1, 8, room, 0xEE, r.choice((0x4C, 0x5C, 0x7C, 0x9C, 0x9A)), r.randrange(2)))
        for _ in range(4):
            p.append((r.randrange(2, 40), r.choice((1, 2, 4, 8, 8, 16, 0)), -1, -1, -1, -1))
    return p


def one(seed):
    name = 'lock%s' % seed
    path = OUT / (name + '.plan')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text('\n'.join(' '.join(map(str, t)) for t in plan(int(seed))) + '\n')
    mine = subprocess.run([str(OUT / 'lockstep'), str(TOP / 'original' / TAPE), str(path)], capture_output=True, text=True).stdout.split('\n')
    where, r = run(name, '', 'lockstep.lua', env={'TI_PASSES': str(path)}, seconds=400)
    next_ = (OUT / (name + '.log')).read_text().split('\n')
    for i, (a, b) in enumerate(zip(mine, next_)):
        if a != b and a and b:
            return '%s: differs\n  computer %s\n  Next     %s' % (seed, a, b), False
    n = min(len(mine), len(next_)) - 1
    rooms = {l.split()[1] for l in next_[:n]}
    return '%s: %d passes equal, %d rooms, last %s' % (seed, n, len(rooms), next_[n - 1]), n > 150


if __name__ == '__main__':
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(['cc', '-O2', '-w', '-DHOST', '-I' + str(TOP / 'src'), '-o', str(OUT / 'lockstep'), str(TOP / 'test/next/lockstep.c'), str(TOP / 'src/rules/rules.c')],
                   check=True, stderr=subprocess.DEVNULL)
    ok = True
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        for text, good in pool.map(one, sys.argv[1:] or ['1', '2', '3', '4']):
            print(text)
            ok &= good
    sys.exit(not ok)
