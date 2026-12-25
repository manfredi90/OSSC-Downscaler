// Sources x output modes of the official firmware, made by its own mode code
// (video_modes.c) and by out_clock.c: one line of tb.v plusargs per case
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "video_modes.h"
#include "avconfig.h"
#include "sc_config_regs.h"
#include "out_clock.h"
#undef printf
// line period (27MHz clocks), lines, interlaced, short line (27MHz clocks,
// every other frame), hsync width (us)
static const struct { const char *n; double lp; int lines, il; double sh, hsw; } S[] = {
 {"SNES", 27e6*1364/21477272.7, 262, 0, 27e6*4/21477272.7, 4.7}, {"NES", 27e6*1364/21477272.7, 262, 0, 27e6*4/21477272.7, 4.7},
 {"MD", 27e6*3420/53693175, 262, 0, 0, 4.7}, {"PCE", 27e6*1365/21477272.7, 263, 0, 0, 4.7}, {"PS1", 27e6*3413/53693175, 263, 0, 0, 4.7},
 {"NeoGeo", 27e6*384/6e6, 264, 0, 0, 4.7}, {"CPS2", 27e6*512/8e6, 262, 0, 0, 4.7}, {"M72", 27e6*512/8e6, 284, 0, 0, 4.7}, {"MK", 27e6*506/8e6, 289, 0, 0, 4.7},
 {"SNESPAL", 27e6*1364/21281370, 312, 0, 0, 4.7}, {"MDPAL", 27e6*3420/53203424, 313, 0, 0, 4.7}, {"PS1PAL", 27e6*3406/53203424, 314, 0, 0, 4.7},
 {"480i", 1716, 525, 1, 0, 4.7}, {"PS1i", 27e6*3413/53693175, 525, 1, 0, 4.7}, {"576i", 1728, 625, 1, 0, 4.7},
 {"480p", 858, 525, 0, 0, 2.3}, {"VGA", 27e6*800/25.175e6, 525, 0, 0, 3.8}, {"576p", 864, 625, 0, 0, 2.3}, {"DOS70", 27e6*800/25.175e6, 449, 0, 0, 3.8},
 {"720p60", 27e6*1650/74.25e6, 750, 0, 0, .54}, {"720p59", 27.027e6*1650/74.25e6, 750, 0, 0, .54}, {"1080i60", 27e6*2200/74.25e6, 1125, 1, 0, .59},
 {"1080p60", 27e6*2200/148.5e6, 1125, 0, 0, .3}, {"1080p50", 27e6*2640/148.5e6, 1125, 0, 0, .3}, {"SXGA", 27e6*1688/108e6, 1066, 0, 0, 1.03}, {"UXGA", 27e6*2160/162e6, 1250, 0, 0, 1.18},
};
extern const avconfig_t tc_default;
static const struct { const char *n; int lm; int sub; } O[] = {
 {"PT", 0, 0}, {"2x", 1, 0}, {"2x256", 1, 4}, {"3x16", 2, 0}, {"3x4", 2, 1}, {"3x256", 2, 5}, {"4x", 3, 0}, {"4x256", 3, 4}, {"5x", 4, 0}, {"5x256", 4, 4}, {"6x", 5, 0}};
int main(int ac, char **av) {
  set_default_vm_table();
  for (unsigned i = 0; i < sizeof S/sizeof S[0]; i++) for (unsigned o = 0; o < sizeof O/sizeof O[0]; o++) {
    avconfig_t cc = tc_default; mode_data_t vi, vo; vm_proc_config_t vc; memset(&vi, 0, sizeof vi);
    double lines_f = S[i].il ? S[i].lines/2.0 : S[i].lines, ff = S[i].lp*S[i].lines - S[i].sh/2;   // mean frame period
    uint32_t pcf = (uint32_t)((S[i].lp*S[i].lines - S[i].sh)/(1+S[i].il));      // a single measured field
    cc.pm_240p = cc.pm_384p = cc.pm_480i = cc.pm_480p = cc.pm_1080i = O[o].lm;
    cc.l2_mode = cc.l3_mode = cc.l4_mode = cc.l5_mode = 0; if (O[o].lm==1) cc.l2_mode=O[o].sub; if (O[o].lm==2) cc.l3_mode=O[o].sub; if (O[o].lm==3) cc.l4_mode=O[o].sub; if (O[o].lm==4) cc.l5_mode=O[o].sub;
    vi.timings.v_hz_x100 = 2700000000.0/pcf; vi.timings.h_synclen = S[i].hsw*27; vi.timings.v_total = S[i].lines; vi.timings.interlaced = S[i].il;
    int lt = S[i].lines, sd = S[i].lp > 1500, grp;
    if (!sd && o > 1) continue;                       // 480p and up: passthrough, Line2x
    if (S[i].il && O[o].sub) continue;
    if (S[i].il && O[o].lm > 3) continue;
    { int r = get_pure_lm_mode(&cc, &vi, &vo, &vc); if (getenv("DBG")) fprintf(stderr, "%s %s r=%d y_rpt=%d\n", S[i].n, O[o].n, r, vc.y_rpt); if (r < 0) continue; }
    if (O[o].lm != vc.y_rpt) continue;                // mode not available
    double h_hz = 27e6/S[i].lp; uint32_t pht = (vc.h_skip+1)*vi.timings.h_total + (((vc.h_skip+1)*vi.timings.h_total_adj*5+50)/100);
    while (h_hz*pht < 25e6 && (vc.si_pclk_mult % 2) == 0) { pht *= 2; vc.h_skip = 2*(vc.h_skip+1)-1; vc.si_pclk_mult /= 2; }
    xclk_t k; memset(&k, 0, sizeof k); k.fp = pcf << (6+S[i].il); k.lines = S[i].lines*(vc.y_rpt+1); k.h_pre = vo.timings.h_total;
    int ok = xclk_solve(&k), h0 = vo.timings.h_total; if (!ok) k.h = h0;
    uint32_t fpm = (uint32_t)(ff*64 + .5); int trim = ok ? xclk_ff(xclk_rate(&k, fpm)) : 0, trim0 = ok ? xclk_ff(xclk_rate(&k, k.fp)) : 0;
    if (ac > 1) { printf("%-8s %-6s in %4u x%u out H %4d->%4d V %4d%c  stock %6.2fMHz  ", S[i].n, O[o].n, pht, vc.si_pclk_mult, h0, k.h, vo.timings.v_total, vo.timings.interlaced?'i':'p', h_hz*pht*vc.si_pclk_mult/1e6);
      if (ok) printf("27 x %u/%u/%u = %6.2fMHz trim %5d (%+.0fppm)\n", k.m, k.n, k.c, 27.*k.m/k.n/k.c, trim, xclk_rate(&k, fpm)/65536./8*k.n/k.m*1e6); else printf("NONE\n"); continue; }
    for (int x = 0; x <= ok; x++) {
      hv_config_reg a={.data=0}, d={.data=0}; hv_config2_reg b={.data=0}, e={.data=0}; hv_config3_reg c={.data=0}, f={.data=0}; xy_config_reg g={.data=0}; xy_config2_reg h={.data=0};
      a.h_total=vi.timings.h_total; a.h_active=vi.timings.h_active; a.h_synclen=vi.timings.h_synclen; b.h_backporch=vi.timings.h_backporch; b.v_active=vi.timings.v_active; b.interlaced=S[i].il;
      c.v_synclen=vi.timings.v_synclen; c.v_backporch=vi.timings.v_backporch; c.h_skip=vc.h_skip; c.h_sample_sel=vc.h_skip/2;
      d.h_total=x?k.h:h0; d.h_active=vo.timings.h_active; d.h_synclen=vo.timings.h_synclen; e.h_backporch=vo.timings.h_backporch; e.v_total=vo.timings.v_total; e.v_active=vo.timings.v_active; e.interlaced=vo.timings.interlaced;
      f.v_synclen=vo.timings.v_synclen; f.v_backporch=vo.timings.v_backporch; f.v_startline=vc.framesync_line;
      g.x_size=vc.x_size; g.y_size=vc.y_size; g.y_offset=vc.y_offset; h.x_offset=vc.x_offset; h.x_start_lb=vc.x_start_lb; h.y_start_lb=vc.y_start_lb; h.x_rpt=vc.x_rpt; h.y_rpt=vc.y_rpt;
      printf("%s_%s_%s|+X=%d +LP=%d +LINES=%d +IL=%d +SH=%d +HSW=%d +PHT=%u +MULT=%d +N=%d +M=%d +C=%d +FF0=%d +FF=%d +HI1=%u +HI2=%u +HI3=%u +HO1=%u +HO2=%u +HO3=%u +XY1=%u +XY2=%u|%d|%d|%d\n",
        S[i].n, O[o].n, x?"new":"old", x, (int)lround(S[i].lp*65536), S[i].lines, S[i].il, (int)lround(S[i].sh*65536), (int)(S[i].hsw*1000), pht, vc.si_pclk_mult, k.n, k.m, k.c, trim0, trim,
        a.data, b.data, c.data, d.data, e.data, f.data, g.data, h.data, vc.y_rpt, d.h_total, vo.timings.interlaced);
    }
  }
}
