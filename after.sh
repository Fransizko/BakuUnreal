#!/bin/bash
# After all regions are built: names and metro, the joined street data, sky light and map picture, far pictures
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE/Generator/Tools"; { node geo.js && node --max-old-space-size=9000 world.js && node --max-old-space-size=9000 sky_full.js && powershell -NoProfile -ExecutionPolicy Bypass -File ../../far.ps1 && echo AFTER DONE; } > ../../Logs/after.txt 2>&1; tail -4 ../../Logs/after.txt | cut -c1-200; grep -a "not built\|Error" ../../Logs/after.txt | head
