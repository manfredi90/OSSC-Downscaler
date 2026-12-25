// Output clock from the 27MHz crystal.
//
// The output clock of the stock firmware is a multiple of the TVP7002
// sampling clock, locked to the source hsync: jitter of the source sync (e.g.
// the short line of NTSC NES / SNES) and of the TVP7002 PLL reach the HDMI
// clock. Here it comes from the crystal through the FPGA PLL, at the ratio
// nearest to the source, and follows the source with phase steps of the PLL
// output (rtl/pll_trim.v). All output lines have the same whole number of
// clocks and all frames the same number of lines.
//
// One rule for every source and mode; without a solution the caller keeps the
// stock clock.
#include "out_clock.h"

int32_t xclk_rate(const xclk_t *k, uint32_t fp) {
    // offset of the output frame period without trim (t / m) from the source
    // one, over the offset of one step per clock: 1/8 of a VCO period
    // (27MHz x m/n) per 27MHz clock
    int64_t t = (int64_t)k->h*k->lines*64*k->n*k->c;
    int64_t num = (t - (int64_t)fp*k->m) * 524288;
    int64_t den = (int64_t)fp*k->n;
    return (int32_t)((num + ((num < 0) ? -den : den)/2) / den);
}

int32_t xclk_ff(int32_t rate) {
    // pll_trim.v adds 4 per clock of lag: with the offset lowered by
    // 4 * XCLK_LATE the output settles XCLK_LATE clocks after the input
    return rate - 4*XCLK_LATE;
}

int xclk_solve(xclk_t *k) {
    int i;

    // nominal line length first, then the nearest ones
    for (i = 0; i <= 2*XCLK_DH_MAX; i++) {
        int32_t best = XCLK_RATE_SOLVE + 1;
        uint16_t bn = 0, bm = 0, bc = 0;
        uint64_t t;

        k->h = k->h_pre + ((i & 1) ? (i+1)/2 : -i/2);
        t = (uint64_t)k->h*k->lines*64;     // output clocks per source frame x64
        // output clock <= 165MHz (27 x 64 / 10.4727)
        if (t*27 > (uint64_t)k->fp*(XCLK_PCLK_MAX/1000000))
            continue;
        // highest phase comparator frequency (27MHz / n) with a small offset
        for (k->n = 1; k->n <= 5; k->n++) {
            // VCO 650-1250MHz
            uint32_t c_min = (uint32_t)((650ULL*k->fp + 27*t - 1) / (27*t));
            uint32_t c_max = (uint32_t)((1250ULL*k->fp) / (27*t));
            for (k->c = c_min; k->c <= c_max; k->c++) {
                int32_t r;
                k->m = (uint16_t)((t*k->n*k->c + k->fp/2) / k->fp);
                r = xclk_rate(k, k->fp);
                if (r < 0)
                    r = -r;
                if (r < best) {
                    best = r;
                    bn = k->n;
                    bm = k->m;
                    bc = k->c;
                }
            }
            if (best <= XCLK_RATE_SOLVE)
                break;
        }
        if (bn) {
            k->n = bn;
            k->m = bm;
            k->c = bc;
            return 1;
        }
    }
    return 0;
}
