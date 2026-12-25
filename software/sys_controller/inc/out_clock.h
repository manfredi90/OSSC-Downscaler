#ifndef OUT_CLOCK_H_
#define OUT_CLOCK_H_

#include <stdint.h>

// Output clock from the 27MHz crystal, following the source (out_clock.c; no
// hardware access, also built on the PC by sim/xclk)

// PLL phase step rate (rtl/pll_trim.v), steps per 27MHz clock x65536
#define XCLK_RATE_MAX   9800    // register value (steps >= 5 clocks apart with the lag term)
#define XCLK_RATE_SOLVE 6500    // largest one at the setup
#define XCLK_LATE       200     // output late by this many clocks (see xclk_ff())
#define XCLK_DH_MAX     3       // output line length: up to this many clocks from the nominal one
#define XCLK_PCLK_MAX   165000000UL

typedef struct {
    uint32_t fp;        // source frame period, 27MHz clocks x64 (interlaced: both fields)
    uint32_t lines;     // output lines per source frame
    uint16_t h_pre;     // nominal output line length
    uint16_t h;         // result: output line length and PLL settings, output = 27MHz x m/(n*c)
    uint16_t n, m, c;
} xclk_t;

// step rate needed with the line length and PLL set (positive: faster)
int32_t xclk_rate(const xclk_t *k, uint32_t fp);
// line length and PLL settings for the source, 0 if none
int xclk_solve(xclk_t *k);
// register value for a rate (keeps the output XCLK_LATE clocks late)
int32_t xclk_ff(int32_t rate);

#endif
