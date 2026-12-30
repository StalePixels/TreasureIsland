#!/bin/sh
# run.sh [SEEDS [PASSES]]: compares src/rules with the original's code, with random keys.
# The tape must be in original/.
cd "$(dirname "$0")/../.." || exit 1
mkdir -p build/test
cc -O2 -Wall -Wno-unused -DHOST -DT_THING=1 -DT_LOOK=1000 -DT_ISLAND=0 -DT_DOCK=0 -DT_DECK=0 -Isrc \
   -o build/test/compare test/rules/compare.c src/rules/rules.c test/z80/z80.c || exit 1
bad=0
for s in $(seq 1 "${1:-6}"); do
    ( timeout 60 build/test/compare original/*.tzx "$s" "${2:-60000}" "build/test/times$s.txt" || echo "seed $s failed" ) > "build/test/out$s" &
done
wait
for s in $(seq 1 "${1:-6}"); do cat "build/test/out$s"; grep -q failed "build/test/out$s" && bad=1; done
exit $bad
