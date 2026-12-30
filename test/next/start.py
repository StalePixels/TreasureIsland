#!/usr/bin/env python3
"""start.py: the program with no tape on the card. With the network it gets the tape from the
server and goes on to the title. Without the WiFi module it says so."""
import sys

from next import run

where, r = run('download', '', None, tape=False, seconds=75, lines=[
    'steps', 'limit 30', 'wait basic 20', 'limit 60', 'wait var _g 01', 'snap title'], env={})
print('download', r.returncode, where)
print((r.stdout + r.stderr)[-600:])
sys.exit(r.returncode)
