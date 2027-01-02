#!/bin/bash
# Play a game by hand from the command line: see play.c.
#   tools/play.sh <file> new <seed> <world> <difficulty> [people]     or     tools/play.sh <file> <<< "status"
cd "$(dirname "$0")/.." || exit 1
mkdir -p build/play
/usr/bin/cc -std=gnu17 -O2 -w -Isrc -Isrc/rules -Itools -o build/play/play tools/play.c src/rules/*.c src/view/names.c src/view/say.c -lm || exit 1
exec build/play/play "$@"
