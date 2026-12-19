#!/bin/bash
# mkgenbin.sh <repo> <out>: register generator, built from the firmware's own
# mode setup (video_modes.c) and register packing (av_controller.c)
R=$1; O=$2; shift 2
H=$(cd $(dirname $0) && pwd)
python3 $H/mkgen.py $R $O.c || exit 1
S=$R/software
gcc -O1 -w -Wno-packed-bitfield-compat "$@" -I$S/sys_controller/src -I$S/sys_controller/inc -I$S/sys_controller/config -I$S/sys_controller_bsp -I$S/sys_controller_bsp/drivers/inc \
  -I$S/sys_controller_bsp/HAL/inc -I$S/sys_controller/ic_drivers/it6613 -I$S/sys_controller/ic_drivers/tvp7002 -I$S/sys_controller/ic_drivers/si5351 \
  -I$S/sys_controller/ic_drivers/pcm186x -I$S/sys_controller/ic_drivers/us2066 -I$S/sys_controller/ic_drivers/sh1107 -I$S/sys_controller/ic_drivers/ths7353 \
  -I$S/sys_controller/ic_drivers/isl51002 -I$S/sys_controller/ulibsd -I$R/ip/ibex_qsys -I$R/ip/sc_config/inc -o $O $O.c
