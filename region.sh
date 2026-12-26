#!/bin/bash
# One region from the map to finished tiles: region.sh <id>. Its log is Logs/r_<id>.txt
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE/Generator/Tools"; export BAKU_REGION=$1; L=$HERE/Logs/r_$1.txt; { node --max-old-space-size=5000 names.js && node shopnames.js && node --max-old-space-size=9000 build_city.js && cd "$HERE" && node --max-old-space-size=9000 export_gltf.js $WIN/Generator $WIN/Export; } > $L 2>&1 && echo "$1 ok $(grep -a '^region\|^far blocks\|shop fronts' $L | cut -c1-120 | tr '\n' ' ')" || echo "$1 FAILED: $(grep -a 'Error' $L | head -2 | cut -c1-200)"
