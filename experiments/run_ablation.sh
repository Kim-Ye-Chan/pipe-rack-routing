#!/bin/sh
# ablations: 212 problems x 5 variants x 3 seeds, 120 s, 44 at a time, random order; rows already in rows.csv are skipped
d=new/ablation; mkdir -p $d/runs; touch $d/rows.csv
for f in ../bench/instances/*.txt; do b=$(basename $f .txt); grep -q "^$b " ../bench/impossible.txt && continue; for m in nopen loose repack near rand; do for s in 1 2 3; do grep -q "^$b,$m,$s," $d/rows.csv || echo "$m $s $f"; done; done; done | shuf --random-source=rack8 | xargs -r -P 44 -L1 sh -c 'EXE=rack8 ./run_one.sh new/ablation $0 120 $1 $2 >> new/ablation/rows.csv'
wc -l $d/rows.csv; uptime
