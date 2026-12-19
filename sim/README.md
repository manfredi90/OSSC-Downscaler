Simulation
==========

A Verilator testbench of the video path (TVP7002 frontend, scan converter and
line buffer, the RTL of this repository) driven by the firmware's own mode
setup: for every supported mode it checks the output picture frame by frame.
It does not cover the CPU, the menu or the HDMI transmitter.

Requirements: Verilator 5, gcc/g++, python3 (Debian/Ubuntu:
`apt install verilator g++ python3`).

Run
---

    sim/run.sh

builds the model, runs every configuration with both test patterns and prints
one line per configuration that does not pass (about 10–30 minutes, in
parallel on all cores). Exit status 0: all passed. Results and build files go
to `sim/work/` (not committed).

To compare with another version, check it out next to this one and pass its
path:

    git worktree add ../ds-v1.6.1 v1.6.1
    sim/run.sh ../ds-v1.6.1

How it works
------------

* `mkgen.py` / `mkgenbin.sh`: a host program built from the firmware sources
  (`video_modes.c`, and the register packing of `update_sc_config()` taken from
  `av_controller.c`). For every input mode and menu setting it prints the
  scan converter registers, the ADC samples per line and the output PLL ratio,
  exactly as the firmware computes them.
* `mktb.py` / `prep.sh`: `tb_top.v`, made from the frontend and scan converter
  blocks of `rtl/ossc.v`, so the wiring is the real one. `stubs.v` holds
  behavioral models of the Altera RAM and multipliers.
* `main.cpp`: the source and the checks. The input and output pixel clocks
  run at the exact PLL ratio. The source picture:
  * R: pattern 1, a pseudo-random code constant over blocks of 8 output rows
    (a row read from the wrong place or frame shows up); pattern 2, a
    sawtooth of 64 input lines (the position of every single row)
  * G: a ramp across the active samples (horizontal position, linearity)
  * B: a code per input frame or field (tearing, dropped or repeated frames)

  Checks on every output field after the warm-up: lines per field, clocks per
  line, DE, picture size and position, one input frame per field and
  consecutive frames, rows from the right lines, evenly spaced rows and field
  offsets (pattern 2), no resync.
* Option variants: flicker filter 1–4, line phase 1–3, line blending off
  (environment variables `FLK`, `VPH`, `VBOFF` of the generator); only those
  that change the registers are run.

Single configuration, with per-field details:

    sim/work/<repo>/gen > cfg.txt
    PAT=2 V=1 sim/work/<repo>/model/obj_dir/sim "$(sed -n 1p cfg.txt)" 10
