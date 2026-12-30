#!/bin/bash
# All cars of the list again, with a check of holes: bash autos_all.sh [ids...]   (heavy ones one by one, memory)
cd "$(dirname "$0")"; IDS=${@:-$(node -e "console.log(JSON.parse(require('fs').readFileSync('../../Baku/Content/BakuData/cars.json')).cars.map(c=>c.id).join(' '))")}
H=""; L=""; for i in $IDS; do [ $(stat -c %s data/cars/glb/$i.glb) -gt 45000000 ] && H="$H $i" || L="$L $i"; done
: > data/cars/build_new.log
(echo $L | tr ' ' '\n' | grep . | xargs -n 2 -P 4 node --max-old-space-size=3500 autos_build.js >> data/cars/build_new.log 2>&1) & (echo $H | tr ' ' '\n' | grep . | xargs -n 1 -P 2 node --max-old-space-size=7000 autos_build.js > data/cars/build_heavy.log 2>&1) & wait
cat data/cars/build_heavy.log >> data/cars/build_new.log; echo "$IDS" | tr ' ' '\n' | xargs -n 10 -P 6 node autos_check.js | sort > data/cars/check_after.txt; echo "OK $(grep -c ^OK data/cars/build_new.log)"; grep ^FAIL data/cars/build_new.log; date +%T
