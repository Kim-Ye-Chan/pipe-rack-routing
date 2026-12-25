#!/bin/sh
# main experiment: 212 problems x 7 methods x 3 seeds, 120 s, 44 at a time, random order; rows already in rows.csv are skipped
d=new/main; mkdir -p $d/runs; touch $d/rows.csv
for f in ../bench/instances/*.txt; do b=$(basename $f .txt); grep -q "^$b " ../bench/impossible.txt && continue; for m in edge hybrid negotiate cbs pbs lns order; do for s in 1 2 3; do grep -q "^$b,$m,$s," $d/rows.csv || echo "$m $s $f"; done; done; done | shuf --random-source=rack8 | xargs -r -P 44 -L1 sh -c 'EXE=rack8 ./run_one.sh new/main $0 120 $1 $2 >> new/main/rows.csv'
wc -l $d/rows.csv; uptime
