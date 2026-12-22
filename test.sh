#!/bin/sh
# Builds the simulator and runs every script in tests/ in it, all at once. Screenshots, sound files and logs go to
# build/test/NAME/.
set -eu
cd "$(dirname "$0")"
./build.sh --host
rm -rf build/test
for t in tests/*.txt; do
    out=build/test/$(basename "$t" .txt)
    mkdir -p "$out"
    ( if build/host/noel1_host "$t" "$out" >"$out/log.txt" 2>&1; then echo ok; else echo FAILED; fi >"$out/result" ) &
done
wait
bad=0
for t in tests/*.txt; do
    out=build/test/$(basename "$t" .txt)
    echo "$(cat "$out/result")  $t"
    [ "$(cat "$out/result")" = ok ] || { bad=1; tail -20 "$out/log.txt"; }
done
exit $bad
