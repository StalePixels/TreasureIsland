#!/usr/bin/env python3
"""content.py [FILE ...]: looks for bytes of the original in the NEX and in every file that git
would take. It stops with an error when it finds some.

It takes each run of 12 bytes of the tape that has at least 6 different values."""
import pathlib
import subprocess
import sys

TOP = pathlib.Path(__file__).resolve().parent.parent
tape = (TOP / 'original/Treasure Island (Sinclair).tzx').read_bytes()
N = 12
seen = {}
for data in (tape, bytes(255 - b for b in tape)):
    for i in range(len(data) - N):
        w = data[i:i + N]
        if len(set(w)) >= 6:
            seen.setdefault(w, i)
files = [pathlib.Path(f) for f in sys.argv[1:]]
if not files:
    out = subprocess.run(['git', 'ls-files', '-z', '--cached', '--others', '--exclude-standard'], cwd=TOP, capture_output=True, text=True).stdout
    files = [TOP / f for f in out.split('\0') if f and (TOP / f).is_file()] + sorted(TOP.glob('build/release/*.nex'))
bad = 0
for f in files:
    d = f.read_bytes()
    hits = [i for i in range(len(d) - N) if d[i:i + N] in seen]
    if hits:
        bad += 1
        print(f, len(hits), 'runs, first at', hits[0], 'from the tape at', seen.get(d[hits[0]:hits[0] + N]))
print(len(files), 'files,', bad, 'with bytes of the original')
sys.exit(bad > 0)
