#!/bin/sh
# larger problems: 7 methods x 2 seeds, 300 s, 44 at a time, random order; rows already in rows.csv are skipped
d=new/larger; mkdir -p $d/runs; touch $d/rows.csv
for f in ../bench/large/*.txt; do b=$(basename $f .txt); cat ../bench/impossible_large.txt ../bench/impossible_packing_large.txt | grep -q "^$b " && continue; for m in repack hybrid edge negotiate cbs pbs lns; do for s in 1 2; do grep -q "^$b,$m,$s," $d/rows.csv || echo "$m $s $f"; done; done; done | shuf --random-source=rack8 | xargs -r -P 44 -L1 sh -c 'EXE=rack8 ./run_one.sh new/larger $0 300 $1 $2 >> new/larger/rows.csv'
wc -l $d/rows.csv; uptime
