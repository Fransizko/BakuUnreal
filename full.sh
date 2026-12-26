#!/bin/bash
# After all regions are rebuilt: light, far pictures, then everything into Unreal. Log: Logs/full.txt, Logs/step.txt
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE"; { date +%H:%M; bash after.sh; date +%H:%M; MORE="-more fresh" bash step.sh "$1"; date +%H:%M; } > Logs/full.txt 2>&1
