#!/bin/sh
cd "$(dirname "$0")" && python3 mkcopy.py && verilator --binary --timing -O3 -CFLAGS "-O3" -Wno-fatal -Wno-lint -Wno-style -Wno-TIMESCALEMOD -Wno-UNOPTFLAT --top-module tb tb.v sc_sim.v fe_sim.v stubs.v ../../rtl/linebuf_top.v ../../rtl/pll_trim.v -I../../rtl -o tb
