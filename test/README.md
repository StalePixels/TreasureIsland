# Tests

The tape must be in `original/`. Files go to `build/test/`.

| Variable | |
|---|---|
| `TREASURE_HARNESS` | the folder of pinesy-harness |
| `TREASURE_BUILD` | `release` or `debug`. `release` is the default |
| `TREASURE_HZ` | `60`: `next.py` runs at 60 Hz |
| `TREASURE_IMAGES` | the folder for the copies of the SD card image. The harness has its own default |

- `rules/run.sh [SEEDS [PASSES]]` runs the code of the original, in the Z80 of `z80/`, and `src/rules` with the same random keys. It compares the state, the cells and the pixels after each pass. Now and then it puts Jim in another room, beside a pirate, or at the shed or the ship. "With other pixels" counts the passes in which the original shows Jim twice in place of Silver.
- `next/lockstep.py [SEED ...]` runs the rules on the emulated Next and on this computer, and compares each pass.
- `next/next.py NAME ...` plays the scenarios in it on the emulated Next. They take snapshots, and the log has the frames and when each picture was ready.
- `next/start.py` starts the program without the tape on the card. It comes from the server, so this needs the network.
- `sound/sound.py` compares the levels of the sounds with the speaker of the original. With `previews` it writes them to `build/preview/`.
- `content.py` looks for bytes of the original in the NEX and in every file for git. Run it before a release.
- `../tools/map/check.py` checks the map.

`z80/` is by Nicolas Allemand, under the licence in it.
