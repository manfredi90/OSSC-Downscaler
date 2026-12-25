Output clock from the crystal: simulation of the whole video path
==================================================================

Source hsync / vsync (NTSC SNES / NES with their short line) -> model of the
TVP7002 PLL -> `tvp7002_frontend.v` -> `scanconverter.v` with its 2-line buffer
-> HDMI timing, with the stock output clock (`_old`: TVP7002 clock x n) or the
crystal one (`_new`: FPGA PLL + `pll_trim.v`, closed loop). `cases.c` makes the
register values and the clock with the firmware's own code (`video_modes.c`,
`out_clock.c`).

    sh build.sh && sh build_tb.sh
    ./cases table                       # clock found for every source and mode
    python3 runall.py '_new$'           # all of them (slow)
    python3 runall.py SNES_2x           # old and new
    python3 runall.py SNES_2x_new +JIT=20000             # hsync noise, +-20ns
    python3 runall.py SNES_2x_new +EVF=14 +DRIFT=60 +NF=60   # source +60ppm
