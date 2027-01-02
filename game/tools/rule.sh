#!/bin/bash
# Is this rule any good? Two rivals that follow it meet two that do not, over many games on Hard.
#   [GAMES=400] [FIRST=1] [JOBS=12] [WORLDS="0 1 4"] [FLAGS=-DSOMETHING=5] tools/rule.sh "name|file|edit"...
# The edit is one for perl -0p, tried on a copy of a file in src/rules. In it MINE(player) is true for those who follow the rule.
# GAMES is for each world, and each is played twice with the seats changed. 1,200 in all is good to about 3 points:
# try several rules on the same worlds, and see whether the best comes back with another FIRST before believing it.
cd "$(dirname "$0")/.." || exit 1
out=build/rule; part=$(((${GAMES:-400} + 11) / 12 * 2)); rm -rf $out; mkdir -p $out
for v; do
    IFS='|' read -r name file edit <<< "$v"
    mkdir -p "$out/$name/src" "$out/$name/tools"; cp -R src/rules "$out/$name/src/rules"; cp tools/levels.c tools/worlds.h "$out/$name/tools"
    before=$(cksum < "$out/$name/src/rules/$file"); perl -0pi -e "$edit" "$out/$name/src/rules/$file"
    [ "$before" != "$(cksum < "$out/$name/src/rules/$file")" ] || { echo "$name: nothing changed"; exit 1; }
    { echo 'int level_of(int player);'; echo '#define MINE(player) (level_of(player) == 1)'; echo '#define LEVEL_OF(g, player) 2'; } > "$out/$name/mine.h"
    /usr/bin/cc -std=gnu17 -O2 -w $FLAGS -I"$out/$name/src" -I"$out/$name/src/rules" -include "$out/$name/mine.h" -o "$out/$name/play" "$out/$name/tools/levels.c" "$out/$name"/src/rules/*.c -lm || exit 1
done
for v; do for w in ${WORLDS:-0 1 4}; do for i in 0 1 2 3 4 5; do name=${v%%|*}; echo "'$out/$name/play' $w $((i * part / 2 + ${FIRST:-1})) $part 1 2 > '$out/$name/$w-$i.txt'"; done; done; done |
    tr '\n' '\0' | xargs -0 -P "${JOBS:-12}" -n 1 sh -c || exit 1
for v; do cat "$out/${v%%|*}"/?-?.txt | awk -v name="${v%%|*}" '{ all += $2; won += $3; for (i = 4; i <= 7; i++) s[i] += $i }
    END { printf "%-20s wins %.1f%% (+-%.1f) of %d; on turn 50 cities %.1f against %.1f, people %.0f against %.0f\n", name, 100 * won / all, 50 / sqrt(all), all, s[4] / all / 2, s[5] / all / 2, s[6] / all / 2, s[7] / all / 2 }'; done
