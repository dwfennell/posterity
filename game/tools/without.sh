#!/bin/bash
# What is each habit of the rivals worth? Two that go without it meet two complete ones, over many games.
#   [LEVEL=2] [GAMES=180] [FIRST=1] [JOBS=12] [WORLDS="0 1 4"] tools/without.sh [name, or "name|edit;;edit"]...
# An edit is a sed command, tried on a copy of the rivals' files, with two semicolons between them. Without one, those in without.txt.
# Under 50%: they miss it. About 50%: it does not help them win, though it may make them livelier or more alike people.
# GAMES is for each world. With 540 in all a result is good to about 4 points, and of forty tries two are off by more,
# so see whether it comes back with another FIRST before believing it.
cd "$(dirname "$0")/.." || exit 1
out=build/without games=$(((${GAMES:-180} + 5) / 6)) first=${FIRST:-1} flags="-std=gnu17 -O2 -w -Isrc -Isrc/rules"
rm -rf $out; mkdir -p $out/full
if [ $# = 0 ]; then while IFS= read -r line; do [[ -z $line || $line == "#"* ]] || set -- "$@" "$line"; done < tools/without.txt; fi
# A name alone stands for the line in without.txt that begins with it.
for v; do shift; [[ $v == *"|"* ]] || { v=$(grep "^$v|" tools/without.txt) || { echo "no such habit" >&2; exit 1; }; }; set -- "$@" "$v"; done
# The names of one side's functions are hidden, so that the two do not mix.
side() {        # <folder> <prefix>
    for f in "$1"/*.c; do /usr/bin/cc $flags -Dai_start=$2_ai_start -Dai_step=$2_ai_step -c "$f" -o "${f%.c}.o" || return 1; done
    ld -r -exported_symbol _$2_ai_start -exported_symbol _$2_ai_step -o "$1.o" "$1"/*.o
}
cp src/rules/ai*.[ch] $out/full
side $out/full old || exit 1
mkdir -p $out/rules
for f in src/rules/*.c; do
    define=; [ "$(basename "$f")" = game.c ] && define="-Dai_start=match_start -Dai_step=match_step"
    /usr/bin/cc $flags $define -c "$f" -o "$out/rules/$(basename "${f%.c}").o" || exit 1
done
/usr/bin/cc $flags -Dai_start=new_ai_start -Dai_step=new_ai_step -c tools/match.c -o $out/rules/match.o || exit 1
build() {       # <variant>
    name=${1%%|*} copy=$out/${1%%|*} edits=${1#*|}
    lines=${edits//;;/$newline}
    mkdir -p "$copy"; cp src/rules/ai*.[ch] "$copy"
    while IFS= read -r e; do
        before=$(cat "$copy"/*.[ch] | cksum)
        sed -i '' -E "$e" "$copy"/*.[ch] || exit 1
        [ "$before" != "$(cat "$copy"/*.[ch] | cksum)" ] || { echo "$name: nothing changed by $e"; exit 1; }
    done <<< "$lines"
    side "$copy" new || { echo "$name does not compile"; exit 1; }
    /usr/bin/cc -o "$copy/match" "$copy.o" $out/full.o $out/rules/*.o -lm || exit 1
}
export -f side build; newline=$'\n'; export out flags newline
printf '%s\0' "$@" | xargs -0 -P "${JOBS:-12}" -n 1 bash -c 'build "$0"' || exit 1
for v in "$@"; do for w in ${WORLDS:-0 1 4}; do for i in 0 1 2 3 4 5; do echo "'$out/${v%%|*}/match' $w $((i * games + first)) $games ${LEVEL:-2} > '$out/${v%%|*}/$w-$i.txt'"; done; done; done > $out/jobs
[ -n "$CHECK" ] && { echo "all $# compile"; exit; }
tr '\n' '\0' < $out/jobs | xargs -0 -P "${JOBS:-12}" -n 1 sh -c || exit 1
for v in "$@"; do
    cat $out/"${v%%|*}"/?-?.txt | awk -v name="${v%%|*}" '
        { all += $2; turns += $3; n[$1] += $2; for (i = 4; i <= 9; i++) { w[$1] += $i; won += $i; k[i] += $i; o[i] += $(i + 6) } }
        END { printf "%5.1f%%  %-22s", 100 * won / all, name; for (i in n) printf " world %d %4.1f", i, 100 * w[i] / n[i]; printf "  turns %d, space %d against %d (+-%.1f)\n", turns / all, k[8], o[8], 50 / sqrt(all) }'
done | sort -n | tee $out/result.txt
