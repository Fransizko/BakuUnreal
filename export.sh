#!/bin/bash
# Generator -> Export (written next to the old one, then swapped)
cd /d/BakuUnreal; rm -rf ExportNew; mkdir -p ExportNew; node --max-old-space-size=9000 export_gltf.js D:/BakuUnreal/Generator D:/BakuUnreal/ExportNew | grep -E "tiles|missing|rooms|Error" ; [ -s ExportNew/manifest.json ] && rm -rf Export && mv ExportNew Export; powershell -NoProfile -ExecutionPolicy Bypass -File far.ps1; for f in cityinfo pavements cars fronts mapNames rooms; do cp Export/Data/$f.json Baku/Content/BakuData/; done
