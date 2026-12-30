#!/usr/bin/env python3
"""sound.py: compares the levels that the Next makes with the speaker of the original's code.
sound.py previews: also writes build/preview/*.wav, with the notes of the AY chip."""
import os
import re
import struct
import subprocess
import sys
import wave

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(TOP, 'test', 'next'))
from next import OUT, TAPE, run  # noqa: E402

SOUNDS = ['take', 'dig', 'die']         # in the order of samples_make()
RATE, LINE = 15600, 224                 # 312 lines at 50 Hz
PAD = 320


def original(name):
    subprocess.run(['cc', '-O2', '-w', '-o', str(OUT / 'sound'), TOP + '/test/sound/original.c', TOP + '/test/z80/z80.c'], check=True)
    t = [l.split() for l in subprocess.run([str(OUT / 'sound'), TOP + '/original/' + TAPE, name], capture_output=True, text=True).stdout.split('\n') if l]
    length, out, level, at, i = int(t[-1][0]), [], 0, 0, 0
    edges = [(int(a), int(b)) for a, b in t[:-1]]
    while at + LINE <= length:
        high, now = 0, at
        while i < len(edges) and edges[i][0] < at + LINE:
            high += (edges[i][0] - now) * level
            now, level = edges[i]
            i += 1
        high += (at + LINE - now) * level
        out.append(high / LINE)
        at += LINE
    return out


def loud(v, n=156):
    """How much a sound moves, in pieces of 10 ms."""
    out = []
    for i in range(0, len(v) - n, n):
        p = v[i:i + n]
        m = sum(p) / n
        out.append((sum((x - m) ** 2 for x in p) / n) ** .5)
    return out


def ay(fx):
    """The notes of src/sound.c, at RATE."""
    text = open(TOP + '/src/sound.c').read()
    rows = re.findall(r'^    \{ (\{.*\}) \},', text[text.index('notes[][5]'):], re.M)
    notes = [[int(v) for v in q.split(',')] for q in re.findall(r'\{ ([-\d, ]+) \}', rows[fx])][:-1]
    out, phase, seed, noise, held = [], [0, 0], 1, 0, 0
    for _ in range(5 if fx == 2 else 1):
        for period, frames, volume, slide in notes:
            for f in range(frames):
                v = volume - f * volume // frames
                a = [0 if x <= 0 else 2 ** ((x - 15) / 2) for x in (v, v >> 1)]
                for _s in range(RATE // 50):
                    if period:
                        s = 0
                        for c in (0, 1):
                            phase[c] += 1773400 / 16 / (period + f * slide + c) / RATE
                            s += a[c] * (1 if phase[c] % 1 < .5 else -1)
                    else:
                        held -= 1773400 / 16 / (12 + f) / RATE
                        while held < 0:
                            seed = (seed >> 1) ^ (0x14000 if seed & 1 else 0)
                            noise, held = 1 if seed & 1 else -1, held + 1
                        s = a[0] * noise
                    out.append(s)
    return out


def main():
    where, r = run('levels', '', '../sound/levels.lua', env={})
    data = (OUT / 'levels.log').read_bytes()
    at, ok, mine = 0, True, {}
    for name in SOUNDS:
        want = original(name)
        got = [(b - 68) / (LINE / 2) for b in data[at:at + len(want)]]
        mine[name] = got
        a, b = loud(want), loud(got)
        worst = max(abs(x - y) for x, y in zip(a, b))
        end = data[at + len(want) - 2:at + len(want) + 40]
        quiet = next(i for i in range(at, len(data)) if data[i:i + PAD] == bytes([128]) * PAD) - at
        print('%s: the original has %d levels, the Next %d. Loudness differs by %.3f at the most' % (name, len(want), quiet, worst))
        ok &= abs(quiet - len(want)) < len(want) * .02 and worst < .25
        at += quiet + PAD
    if 'previews' in sys.argv:
        os.makedirs(TOP + '/build/preview', exist_ok=True)
        for fx, (name, base) in enumerate((('take', 'take'), ('key', 'take'), ('dig', 'dig'), ('die', 'die'), ('cutlass', 'take'))):
            a, b = [(v - .5) * .47 for v in mine[base]], [v * .35 for v in ay(fx)]
            n = max(len(a), len(b)) + 1500
            a, b = a + [0] * (n - len(a)), b + [0] * (n - len(b))
            with wave.open(TOP + '/build/preview/%s.wav' % name, 'wb') as w:
                w.setnchannels(1), w.setsampwidth(2), w.setframerate(RATE)
                w.writeframes(b''.join(struct.pack('<h', int(max(-1, min(1, x + y)) * 26000)) for x, y in zip(a, b)))
    sys.exit(not ok)


main()
