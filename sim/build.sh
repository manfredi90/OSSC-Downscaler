#!/bin/bash
# build.sh <repo> <dir>: Verilator model of the frontend + scan converter
R=$1; D=$2; shift 2
H=$(cd $(dirname $0) && pwd)
$H/prep.sh $R $D || exit 1
cd $D && verilator --cc --exe --build -j $(nproc) -O3 --x-assign fast --x-initial fast -Wno-fatal -Wno-WIDTH -Wno-UNUSED -Wno-PINCONNECTEMPTY -Wno-CASEINCOMPLETE \
  -Wno-UNOPTFLAT -Wno-DECLFILENAME -Wno-MULTIDRIVEN -Wno-TIMESCALEMOD -Wno-LATCH -Wno-COMBDLY -Wno-BLKANDNBLK -Wno-INITIALDLY \
  --top-module tb_top -CFLAGS "-O2 -std=c++17" "$@" \
  tb_top.v stubs.v tvp7002_frontend.v scanconverter.v linebuf_top.v linebuf.v videogen.v $H/main.cpp -o sim > build.log 2>&1
[ -x obj_dir/sim ] || { tail -20 build.log; exit 1; }
