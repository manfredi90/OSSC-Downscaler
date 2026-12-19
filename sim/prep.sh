#!/bin/bash
# prep.sh <repo> <dir>: copy of the RTL for Verilator, with a few sim-only
# syntax fixups (Verilator does not accept them as written for Quartus)
R=$1; D=$2; H=$(cd $(dirname $0) && pwd)
rm -rf $D; mkdir -p $D
cp $R/rtl/{tvp7002_frontend.v,scanconverter.v,linebuf_top.v,linebuf.v,videogen.v,lat_tester_includes.v} $D/
sed -i -E "s/^wire \[3:0\] (SL_[LC]_STR)\[([0-9]):0\] = (.*);/wire [3:0] \1[\2:0];\nassign \1 = \3;/" $D/scanconverter.v
sed -i -E "s/^wire \[2:0\] LC_SAMPLES;/reg [2:0] LC_SAMPLES;/" $D/tvp7002_frontend.v
sed -i -E "s/^wire bfi_frame;/reg bfi_frame;/" $D/scanconverter.v
python3 $H/mktb.py $R $D/tb_top.v
cp $H/stubs.v $D/
