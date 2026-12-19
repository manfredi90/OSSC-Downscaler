#!/bin/bash
# run.sh [repo]: full simulation run (see README.md)
#   repo: firmware checkout to test (default: this one), e.g. an older tag
#         checked out with "git worktree add" for a comparison
H=$(cd $(dirname $0) && pwd)
R=$(cd ${1:-$H/..} && pwd)
W=$H/work/$(basename $R)
mkdir -p $W
echo "firmware: $R ($(git -C $R describe --tags --always 2>/dev/null))"
$H/build.sh $R $W/model || exit 1
$H/mkgenbin.sh $R $W/gen || exit 1
# every mode with the default settings, then the option variants (only the
# variants that change the registers)
: > $W/cfg_all.txt
for v in "" "FLK=1" "FLK=2" "FLK=3" "FLK=4" "VPH=1" "VPH=2" "VPH=3" "VBOFF=1" "FLK=3 VPH=2"; do
  env $v $W/gen | sed "s/|out=/|$v out=/" >> $W/cfg_all.txt
done
sort -u -t'|' -k2,4 -k6,11 $W/cfg_all.txt > $W/cfg.txt
echo "configurations: $(wc -l < $W/cfg.txt)"
fail=0
for P in 1 2; do
  PAT=$P $H/runall.sh $W/model/obj_dir/sim $W/cfg.txt 10 > $W/res_pat$P.txt
  ok=$(grep -c ' ok$' $W/res_pat$P.txt)
  echo "pattern $P: $ok ok / $(wc -l < $W/cfg.txt)"
  grep -v " ok$" $W/res_pat$P.txt | grep -v "^    ERR" | sed 's/^/  /'
  [ $ok -eq $(wc -l < $W/cfg.txt) ] || fail=1
done
echo "results: $W/res_pat1.txt, $W/res_pat2.txt"
exit $fail
