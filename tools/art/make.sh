#!/bin/sh
# Makes gfx/own/own.bin, src/own.h, src/view/space.h and src/view/sprites.h from the programs here.
set -e
here=$(cd "$(dirname "$0")" && pwd); top=$(cd "$here/../.." && pwd); w=$top/build/own
mkdir -p "$w" "$top/gfx/own"; cd "$here"
python3 -B pack_view.py "$w" & python3 -B pack_sprites.py "$w" & python3 -B dash.py "$w" & python3 -B font.py "$w" & python3 -B menu.py "$w" & wait
python3 -B pack_own.py "$w" "$top/gfx/own/own.bin" "$top/src/own.h" "$top/src/view/pages.inc"
cp "$w/space.h" "$w/sprites.h" "$top/src/view/"
