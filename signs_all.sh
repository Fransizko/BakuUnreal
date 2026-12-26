#!/bin/bash
# Shop boards of every region whose boards are older than the region itself. While build_all.sh runs it follows behind it. bash signs_all.sh [jobs]
HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd); WIN=$(cygpath -m "$HERE"); mkdir -p "$HERE/Logs"
cd "$HERE"; one() { D=Generator/Tools/data/full/regions/$1/out/Textures; M=Export/R/$1/manifest.json; [ -f $M ] || exit 0; [ -f $D/names0.png ] && [ $D/names0.png -nt $M ] && exit 0; bash signs.sh $1 | tail -1; }; export -f one
while :; do node -e "for(const r of JSON.parse(require('fs').readFileSync('Generator/Tools/data/full/regions.json')))console.log(r.id)" | xargs -P ${1:-1} -I{} bash -c 'one {}'; grep -q "ALL DONE" Logs/all.txt && [ -z "$again" ] && again=1 && continue; [ -n "$again" ] && break; sleep 20; done; echo SIGNS DONE
