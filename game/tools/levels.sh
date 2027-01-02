#!/bin/bash
# How much easier is one level than another? Two rivals of each meet, over many games.
#   [WORLDS="0 1 4"] [FIRST=1] tools/levels.sh [easier level: 1] [harder level: 2] [games on each kind of world: 180] [games at once: 6]
# 0 is Gentle, 1 Fair, 2 Hard. 50% would mean no easier.
set -e
cd "$(dirname "$0")/.."
easy=${1:-1} hard=${2:-2} games=${3:-180} jobs=${4:-6}
out=build/levels; rm -rf $out; mkdir -p $out
/usr/bin/cc -std=gnu17 -O2 -w -Isrc -Isrc/rules '-DLEVEL_OF(g,p)=level_of(p)' -Wno-implicit-function-declaration -o $out/levels tools/levels.c src/rules/*.c -lm
part=$(((games + 5) / 6))
for world in ${WORLDS:-0 1 4}; do for i in 0 1 2 3 4 5; do echo "$out/levels $world $((i * part + ${FIRST:-1})) $part $easy $hard > $out/$world-$i"; done; done | xargs -P "$jobs" -I{} sh -c "{}"
cat $out/?-? | awk '{ n += $2; w += $3; for (i = 4; i <= 7; i++) s[i] += $i }
    END { printf "easier wins %.1f%% (+-%.1f) of %d games; turn 50 cities %.1f against %.1f, people %.0f against %.0f\n", 100 * w / n, 50 / sqrt(n), n, s[4] / n / 2, s[5] / n / 2, s[6] / n / 2, s[7] / n / 2 }'
