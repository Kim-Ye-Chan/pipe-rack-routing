#!/bin/sh
# run_one.sh DIR METHOD SECONDS SEED FILE : solve one problem, check it, print a row; last columns: solve time, sum of single-pipe shortest lengths, length before refinement, after 1/4 and after all of REF seconds
o=$1/runs/$(basename $5 .txt)_$2_$4.out; mkdir -p $1/runs
r=$(./${EXE:-rack8} solve $2 $3 $4 $5 $o); c=$(python3 -c "import check2,sys;r=check2.check('$5','$o');print(r['ok'],r['pipes'],int(r['solved']),r['length'])")
echo "$(basename $5 .txt),$2,$4,$(echo $c | tr ' ' ','),$(echo $r | cut -d' ' -f3,7-10 | tr ' ' ',')"
