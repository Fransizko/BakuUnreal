#!/bin/bash
# Draws the shop boards and name plates of one region: signs.sh <id>
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE/Generator/Tools"; export BAKU_REGION=$1; D=data/full/regions/$1; N=$(node -p "Math.min(4,Math.ceil(JSON.parse(require('fs').readFileSync('$D/boards.json')).cells.length/512))"); powershell -NoProfile -ExecutionPolicy Bypass -File data/signs/names.ps1; for ((k=0;k<N;k++)); do powershell -NoProfile -ExecutionPolicy Bypass -File data/signs/boards.ps1 -atlas $k; done; echo "$1 boards $N"
