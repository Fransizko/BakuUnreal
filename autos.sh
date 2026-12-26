#!/bin/bash
# Makes all chosen cars again: bash autos.sh [ids...]
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE/Generator/Tools"; (cd data/cars; node images.js >/dev/null); B=${BLENDER:-/d/Blender/blender-5.3.1-windows-x64/blender.exe}; for i in 0 1 2; do "$B" -b --factory-startup --python data/cars/small.py -- $i 3 >/dev/null 2>&1 & done; wait
IDS=${@:-$(node -e "const fs=require('fs');for(const m of JSON.parse(fs.readFileSync('data/cars/fleet.json')))if(!m.drop&&fs.existsSync('data/cars/glb/'+m.id+'.glb'))console.log(m.id)")}
echo $IDS | tr ' ' '\n' | xargs -n 4 -P 7 node --max-old-space-size=3500 autos_build.js > data/cars/build.log 2>&1; grep -c ^OK data/cars/build.log; grep ^FAIL data/cars/build.log
node tyres.js fix   # dark rubber on every wheel
