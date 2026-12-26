#!/bin/bash
# Generator -> Export (written next to the old one, then swapped)
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE"; rm -rf ExportNew; mkdir -p ExportNew; node --max-old-space-size=9000 export_gltf.js $WIN/Generator $WIN/ExportNew | grep -E "tiles|missing|rooms|Error" ; [ -s ExportNew/manifest.json ] && rm -rf Export && mv ExportNew Export; powershell -NoProfile -ExecutionPolicy Bypass -File far.ps1; for f in cityinfo pavements cars fronts mapNames rooms; do cp Export/Data/$f.json Baku/Content/BakuData/; done
