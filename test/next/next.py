#!/usr/bin/env python3
"""next.py NAME ...: runs the program on an emulated Next with the pinesy harness.

Each scenario below is a plan for play.lua. TREASURE_HARNESS is the folder of pinesy-harness,
TREASURE_BUILD
the build (release), TREASURE_HZ 60 for a picture of 60 Hz. The snapshots are in the folder that it prints."""
import concurrent.futures
import os
import pathlib
import subprocess
import sys

TOP = pathlib.Path(__file__).resolve().parent.parent.parent
OUT = TOP / 'build/test'
BUILD = os.environ.get('TREASURE_BUILD', 'release')
TAPE = 'Treasure Island (Sinclair).tzx'

DOCK = '30 keys 0\n5 keys \nroom=3 keys \n'
SHIP = DOCK + '65 set g 7=184 8=156\n1 keys Q\nroom=4 keys \n'
ISLAND = SHIP + '70 set g 7=208\n1 keys 0P\nroom=5 keys \n'


def go(room, x, y, more=''):
    """From the first room to a place in another: over its edge, so that the program enters it."""
    return ISLAND + '10 keys P\n0 set g 0=%d 7=%d 8=%d 1=9\nroom=%d keys \n' % (room - 1, 0xEE, y, room) + '12 set g 7=%d 8=%d\n' % (x, y) + more


# game_t: 0 room, 1 lives, 2 score, 3 have, 4 found, 5 armed, 6 over, 7 x and 8 y of Jim
SCENES = {
    'boot': '20 end',
    # for docs/screenshots: a pirate throws while Jim comes with a cutlass; the shed with a pirate and bones
    'shot1': go(66, 0xB8, 0x3C, '1 set g 3=1 5=1\n1 keys O\n5 keys M\n4 snap shot1\n3 snap shot1b\n3 snap shot1c\n1 end'),
    'shot2': go(48, 0xC8, 0x40, '1 keys O\n9 snap shot2\n1 end'),
    # the last life goes: the pirate of room 66, the fade, the last page and the title
    'death': go(66, 0x90, 0x3C, '1 set g 1=1 2=48\n0 keys O\n20 keys \n10 snap sinks\nroom=0 keys \n60 snap page\nroom=1 keys \n40 snap title\n1 end'),
    # the player quits
    'quit': ISLAND + '10 keys TB\n5 keys \nroom=0 keys \n60 snap page\n1 end',
    'start': '10 snap title\n' + DOCK + '50 snap dock\n15 set g 7=184 8=156\n1 keys Q\nroom=4 keys \n60 snap ship\n30 set g 7=208\n1 keys 0P\n10 snap jump\nroom=5 keys \n10 snap island\n1 end',
    'key': go(48, 0x90, 0x50, '10 snap key\n1 end'),
    'fight': go(7, 0x90, 0x3C, '5 set g 3=1 5=1\n1 keys O\n10 snap armed\n1 keys M\n6 snap thrown\n1 keys \n30 snap hit\n1 end'),
    'shed': go(61, 0x70, 0x50, '10 snap shed\n1 end'),
    # the key opens the shed, the treasure is in it, and the ship waits
    'whole': go(48, 0xC8, 0x40, '2 snap key\n1 keys O\n25 keys \n10 snap taken\n5 keys O\n0 set g 0=62 7=2 8=64 1=9\nroom=61 keys \n'
                '80 snap dug\n10 keys P\n0 set g 0=28 7=238 8=92 1=9\nroom=29 keys \n'
                '12 set g 7=168 8=92\n1 snap ship2\n1 keys O\n30 keys \n10 snap won\n40 keys M\n5 keys \nroom=0 keys \n30 snap page\n1 end'),
    # H stops the rules, and T lets them go on
    'pause': ISLAND + '10 keys H\n5 keys \n40 keys T\n5 keys \n10 end',
    # Jim walks along a free line: his speed, and a new picture in each frame
    'speed': go(66, 8, 0x7C, '1 keys P\n35 keys \n1 end'),
}


def run(name, plan, probe='play.lua', lines=(), env=None, tape=True, seconds=60):
    OUT.mkdir(parents=True, exist_ok=True)
    scn = OUT / (name + '.scn')
    copy = OUT / 'tape.tzx'
    if tape:
        copy.write_bytes((TOP / 'original' / TAPE).read_bytes())
    scn.write_text('\n'.join(
        ['put %s/build/%s/TreasureIsland.nex /ti/ti.nex' % (TOP, BUILD)] + (['put %s /ti/tape.tzx' % copy] if tape else [])
        + ['autostart .cd "/ti"'] + (['autostart MOVE "tape.tzx" TO "%s"' % TAPE] if tape else [])
        + ['autostart .nexload ti.nex', 'timeout 100', 'no-network' if tape else 'live cdn.nextbestnetwork.com']
        + (['mame -nothrottle'] if tape else []) + ([] if 'steps' in lines else ['seconds %d' % seconds])
        + (['map %s/build/%s/tmp/TreasureIsland.map' % (TOP, BUILD)] if 'steps' in lines else []) + list(lines)) + '\n')
    e = dict(os.environ, PINESY_HARNESS_RUNS=str(TOP / 'build/runs'),
             TI_MAP=str(TOP / ('build/%s/tmp/TreasureIsland.map' % BUILD)), TI_OUT=str(OUT / (name + '.log')), TI_PLAN=plan, **(env or {}))
    if 'TREASURE_IMAGES' in os.environ:
        e['PINESY_HARNESS_IMAGES'] = os.environ['TREASURE_IMAGES']
    if probe:
        e['PINESY_HARNESS_PROBE'] = str(TOP / 'test/next' / probe)
    r = subprocess.run([os.environ['TREASURE_HARNESS'] + '/run.py', str(scn)], env=e, capture_output=True, text=True)
    return TOP / 'build/runs' / name / 'latest', r


if 'TREASURE_HARNESS' not in os.environ:
    sys.exit('TREASURE_HARNESS: the folder of pinesy-harness')


if __name__ == '__main__':
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        for n, (where, r) in zip(sys.argv[1:], pool.map(lambda n: run(n, SCENES[n], env={'TI_60': '1'} if os.environ.get('TREASURE_HZ') == '60' else {}), sys.argv[1:])):
            log = OUT / (n + '.log')
            print(n, where, r.returncode, log.read_text().split('\n')[-2:-1] if log.exists() else r.stdout[-1500:] + r.stderr[-800:])
