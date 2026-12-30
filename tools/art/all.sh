#!/bin/sh
# Paints every picture, and makes the palettes and the masks. The tape must be in original/.
set -e
cd "$(dirname "$0")/../.."
python3 tools/tables.py
python3 tools/art/blocks.py
python3 tools/art/figures.py
python3 tools/art/screens.py
python3 tools/art/ground.py
tools/masks.py palette land art/block/01.png
tools/masks.py palette cast art/jim/00.png
tools/masks.py palette loading art/loading/screen.png
tools/masks.py make
tools/masks.py check
