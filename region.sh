#!/bin/bash
# One region from the map to finished tiles: region.sh <id>. Its log is Logs/r_<id>.txt
cd /d/BakuUnreal/Generator/Tools; export BAKU_REGION=$1; L=/d/BakuUnreal/Logs/r_$1.txt; { node --max-old-space-size=5000 names.js && node shopnames.js && node --max-old-space-size=9000 build_city.js && cd /d/BakuUnreal && node --max-old-space-size=9000 export_gltf.js D:/BakuUnreal/Generator D:/BakuUnreal/Export; } > $L 2>&1 && echo "$1 ok $(grep -a '^region\|^far blocks\|shop fronts' $L | cut -c1-120 | tr '\n' ' ')" || echo "$1 FAILED: $(grep -a 'Error' $L | head -2 | cut -c1-200)"
