#!/bin/sh
# cases: the firmware's own mode and clock code, built on the PC
cd "$(dirname "$0")"; S=../../software; I=""
for d in $(find $S ../../ip/sc_config ../../ip/osd_generator ../../ip/pll_reconfig -name '*.h' -printf '%h\n' | grep -v libc | sort -u); do I="$I -I$d"; done
gcc -O1 -w -Wno-packed-bitfield-compat -fshort-enums $I -o cases cases.c $S/sys_controller/src/video_modes.c $S/sys_controller/src/avconfig.c $S/sys_controller/src/out_clock.c -Wl,--unresolved-symbols=ignore-all -lm -no-pie
