// Downscaler video path testbench (frontend + scan converter, Verilator).
// One configuration line from gen (the firmware's own mode setup and
// register packing) drives a synthetic source:
//   R: constant over blocks of 8 output rows (pseudo-random code per block),
//      so that a row read from the wrong place or frame shows up
//   G: horizontal ramp over the active samples
//   B: input frame (or field) code
// and checks every output field after the warm-up: timing, picture region,
// B uniform (one input frame per field, consecutive frames), R per row vs
// the expected block codes, G linear along the row.
// PAT=2: R is instead a sawtooth of 64 lines (3 levels per input line), for
// the position of every row: evenly spaced rows, field to field offset.
// V=1: per-field details.
#include "Vtb_top.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>

struct Cfg {
    int idx; std::string src, out, ilo, opts;
    unsigned ht, vt, il, hsw, vsw, hhz, hskip, use_pll;
    unsigned pn, pm, pc;
    uint32_t reg[12];
    int lpn, lpd;
    unsigned y0, vdec, x_start_lb, x_size, x_rpt, rgb, slots, stride, y_size;
};

static std::vector<std::string> split(const std::string &s, char d) {
    std::vector<std::string> v; std::string t; std::stringstream ss(s);
    while (std::getline(ss, t, d)) v.push_back(t);
    return v;
}

static bool parse(const std::string &line, Cfg &c) {
    auto f = split(line, '|');
    if (f.size() < 10) return false;
    c.idx = atoi(f[0].c_str()); c.src = f[1]; c.out = f[2]; c.ilo = f[3]; c.opts = f[4];
    sscanf(f[5].c_str(), "%u %u %u %u %u %u %u %u", &c.ht, &c.vt, &c.il, &c.hsw, &c.vsw, &c.hhz, &c.hskip, &c.use_pll);
    sscanf(f[6].c_str(), "%u %u %u", &c.pn, &c.pm, &c.pc);
    std::stringstream rs(f[7]);
    for (int i = 0; i < 12; i++) rs >> std::hex >> c.reg[i];
    sscanf(f[8].c_str(), "%d %d", &c.lpn, &c.lpd);
    sscanf(f[9].c_str(), "%u %u %u %u %u %u %u %u %u", &c.y0, &c.vdec, &c.x_start_lb, &c.x_size, &c.x_rpt, &c.rgb, &c.slots, &c.stride, &c.y_size);
    return true;
}

static int code_of_block(long b) { long m = ((b % 181) + 181) % 181; return 30 + (int)((m * 73) % 181); }
static int frame_b(long k) { return 40 + 25 * (int)(k % 7); }

struct Pix { uint8_t r, g, b; };
struct OutLine { std::vector<Pix> px; long clocks; int hsw; bool vs_start_mid; };
struct OutField { std::vector<OutLine> lines; int de_lines; long total_lines; bool mid; };

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "usage: sim <cfgline> [frames]\n"); return 2; }
    Cfg c;
    if (!parse(argv[1], c)) { fprintf(stderr, "bad cfg\n"); return 2; }
    int nframes = (argc > 2) ? atoi(argv[2]) : 8;
    int warm = 4;
    bool verbose = getenv("V") != nullptr;
    bool pat2 = getenv("PAT") && atoi(getenv("PAT")) == 2;
    std::vector<double> prevR;
    Verilated::commandArgs(1, argv);
    Vtb_top *t = new Vtb_top;

    // frontend config (hv_in) and output config
    uint32_t hv_in = c.reg[0], hv_in2 = c.reg[1], hv_in3 = c.reg[2];
    unsigned H_ACT = (hv_in >> 12) & 0xfff, H_SL = (hv_in >> 24) & 0xff, H_BP = hv_in2 & 0x1ff;
    unsigned V_SL = hv_in3 & 0xf, V_BP = (hv_in3 >> 4) & 0x1ff;
    uint32_t hv_out = c.reg[3], hv_out2 = c.reg[4], ext = c.reg[10];
    unsigned O_HT = (hv_out & 0xfff) | ((ext & 1) << 12);
    unsigned O_HA = ((hv_out >> 12) & 0xfff) | (((ext >> 1) & 1) << 12);
    unsigned O_VT = (hv_out2 >> 9) & 0x7ff, O_VA = (hv_out2 >> 20) & 0x7ff;
    (void)O_VA;

    t->hv_in_config = c.reg[0]; t->hv_in_config2 = c.reg[1]; t->hv_in_config3 = c.reg[2];
    t->hv_out_config = c.reg[3]; t->hv_out_config2 = c.reg[4]; t->hv_out_config3 = c.reg[5];
    t->xy_out_config = c.reg[6]; t->xy_out_config2 = c.reg[7]; t->misc_config = c.reg[8];
    t->sl_config = c.reg[9]; t->sl_config2 = c.reg[10]; t->sl_config3 = c.reg[11];
    t->use_pll = c.use_pll;

    // clocks: input period 2*m units, output 2*n*c units (exact ratio)
    uint64_t pin = c.use_pll ? 2ull * c.pm : 2, pout = c.use_pll ? 2ull * c.pn * c.pc : 2;
    double fin = (double)c.hhz * c.ht;
    double unit_ns = 1e9 / fin / pin;
    uint64_t p27 = (uint64_t)llround(1e9 / 27e6 / unit_ns);
    if (p27 < 2) p27 = 2;
    p27 &= ~1ull;
    uint64_t t_in = 0, t_out = 0, t_27 = 0;
    bool cin = 0, cout = 0, c27 = 0;

    // source raster state
    unsigned sx = 0, line = 0;      // line within the frame
    long frame = 0;                 // input frames (fields for interlaced input)
    unsigned f0lines = c.il ? (c.vt / 2) : c.vt;    // field 0: lines 0..f0lines-1 + half
    unsigned hsk = c.hskip + 1;

    auto drive = [&]() {
        // syncs (active low)
        bool hs = sx >= c.hsw;
        bool vs = true;
        if (!c.il) {
            vs = !(line < c.vsw);
        } else {
            // field 0 vsync at line 0 start, field 1 at the middle of line f0lines
            long pos = (long)line * c.ht + sx;
            long v0 = 0, v1 = (long)f0lines * c.ht + c.ht / 2;
            long len = (long)c.vsw * c.ht;
            vs = !((pos >= v0 && pos < v0 + len) || (pos >= v1 && pos < v1 + len));
        }
        // field-relative line and frontend ypos
        long fl, fieldk;
        if (!c.il) { fl = line; fieldk = frame; }
        else if (line < f0lines + 1 && !(line == f0lines && sx >= c.ht / 2)) { fl = line; fieldk = frame * 2; }
        else { fl = (long)line - (f0lines + 1); fieldk = frame * 2 + 1; }
        long ypos = fl - (long)(V_SL + V_BP);
        // row index of this line (lines per row lpn/lpd)
        double rowf = ((double)(ypos - (long)c.y0)) * c.lpd / c.lpn;
        long blk = (long)floor(rowf / 8.0);
        int R = code_of_block(blk);
        if (pat2) {
            // fine vertical position: sawtooth of 64 lines, 3 levels per line
            // (interlaced input: field 1 lines half a line lower)
            double pos = (double)ypos + ((c.il && (fieldk & 1)) ? 0.5 : 0.0);
            double m = fmod(pos, 64.0); if (m < 0) m += 64.0;
            R = (int)lround(20 + 3.0 * m);
        }
        double xs = (double)sx / hsk - (double)(H_SL + H_BP);
        double g = 16.0 + 200.0 * xs / (double)H_ACT;
        if (g < 16) g = 16;
        if (g > 216) g = 216;
        int B = frame_b(c.il ? fieldk : frame);
        t->TVP_R_i = R; t->TVP_G_i = (int)lround(g); t->TVP_B_i = B;
        t->TVP_HS_i = hs; t->TVP_VSYNC_i = vs;
    };

    // output capture
    std::vector<OutField> fields;
    OutField cur; OutLine cl; bool have_field = false;
    bool phs = 1, pvs = 1, pde = 0;
    long clk_in_line = 0; int hs_cnt = 0; long out_clk = 0; long vs_fall_clk = -1;
    long resync0 = -1;
    int resync_events = 0;
    unsigned prev_resync = 0;

    t->reset_n = 0;
    drive();
    uint64_t now = 0;
    long in_cycles = 0;
    long total_in = (long)nframes * c.vt * c.ht;
    while (in_cycles < total_in) {
        uint64_t tn = std::min(t_in, std::min(t_out, t_27));
        now = tn;
        bool rin = false, rout = false;
        if (t_in == now) { cin = !cin; t_in += pin / 2; if (cin) rin = true; }
        if (c.use_pll && t_out == now) { cout = !cout; t_out += pout / 2; if (cout) rout = true; }
        if (!c.use_pll) { t_out = UINT64_MAX; rout = rin; }
        if (t_27 == now) { c27 = !c27; t_27 += p27 / 2; }
        t->TVP_PCLK_i = cin; t->pll_out = cout; t->clk27 = c27;
        t->eval();
        if (rin) {
            in_cycles++;
            if (in_cycles == 200) t->reset_n = 1;
            if (++sx == c.ht) { sx = 0; if (++line == c.vt) { line = 0; frame++; } }
            drive();
            t->eval();
        }
        if (rout) {
            out_clk++;
            bool hs = t->HSYNC_sc, vs = t->VSYNC_sc, de = t->DE_sc;
            clk_in_line++;
            if (!hs) hs_cnt++;
            if (phs && !hs) {
                // new line
                cl.clocks = clk_in_line;
                if (have_field) cur.lines.push_back(cl);
                cl = OutLine(); clk_in_line = 0; hs_cnt = 0;
            }
            if (!phs && hs) cl.hsw = hs_cnt;
            if (pvs && !vs) {
                bool mid = (clk_in_line > 20);
                if (have_field) { cur.total_lines = cur.lines.size(); fields.push_back(cur); }
                cur = OutField(); cur.mid = mid; have_field = true;
            }
            if (de) cl.px.push_back({t->R_sc, t->G_sc, t->B_sc});
            phs = hs; pvs = vs; pde = de;
            unsigned rc = t->ds_resync_cnt;
            if (rc != prev_resync) { prev_resync = rc; if (in_cycles > (long)warm * c.vt * c.ht) resync_events++; }
        }
    }
    (void)pde; (void)vs_fall_clk; (void)resync0;

    // ---- checks ----
    int errors = 0;
    auto err = [&](const char *fmt, auto... a) { if (errors < 12) { printf("    ERR "); printf(fmt, a...); printf("\n"); } errors++; };
    int nf = fields.size();
    // skip the warm-up: fields that start after the warm-up input frames
    int out_per_in = 1;
    int first = std::max(0, nf - (nframes - warm) * out_per_in + 1);
    if (first < 3) first = 3;
    std::vector<int> fcode;
    std::vector<double> rows_r_prev[2];
    int checked = 0;
    for (int fi = first; fi < nf - 0; fi++) {
        OutField &F = fields[fi];
        // timing: lines per field, clocks per line
        long tl = F.lines.size();
        long expect_tl = (c.ilo == "I") ? -1L : (long)O_VT;
        if (expect_tl > 0 && std::labs(tl - expect_tl) > 0) err("field %d: %ld lines (expected %ld)", fi, tl, expect_tl);
        if (c.ilo == "I" && (tl < (long)O_VT / 2 - 1 || tl > (long)O_VT / 2 + 1)) err("field %d: %ld lines (expected ~%u)", fi, tl, O_VT / 2);
        for (size_t li = 1; li + 1 < F.lines.size(); li++)
            if (F.lines[li].clocks != O_HT) { err("field %d line %zu: %ld clocks (expected %u)", fi, li, F.lines[li].clocks, O_HT); break; }
        // DE lines and picture rows
        std::vector<int> de_idx;
        for (size_t li = 0; li < F.lines.size(); li++) if (!F.lines[li].px.empty()) de_idx.push_back(li);
        if (de_idx.empty()) { err("field %d: no DE", fi); continue; }
        unsigned de_w = ((c.reg[9] >> 26) & 1) ? 1920 : O_HA;     // HD standard timing: DE on the 1920x540 window
        for (int li : de_idx) if (F.lines[li].px.size() != de_w) { err("field %d line %d: DE %zu px (expected %u)", fi, li, F.lines[li].px.size(), de_w); break; }
        // picture rows: lines with content (any channel > 8)
        struct Row { int l, r; double R, Rdev, Bm; double g0, g1, gres; };
        std::vector<Row> rows;
        for (int li : de_idx) {
            auto &px = F.lines[li].px;
            int l = -1, r = -1;
            for (int x = 0; x < (int)px.size(); x++) if (px[x].r > 8 || px[x].g > 8 || px[x].b > 8) { if (l < 0) l = x; r = x; }
            if (l < 0) continue;
            Row w{l, r, 0, 0, 0, 0, 0, 0};
            int a = l + 3, b = r - 3;
            if (b <= a) { a = l; b = r; }
            double sr = 0, sb = 0; int n = 0;
            double sx_ = 0, sy = 0, sxx = 0, sxy = 0;
            for (int x = a; x <= b; x++) { sr += px[x].r; sb += px[x].b; n++; sx_ += x; sy += px[x].g; sxx += (double)x * x; sxy += (double)x * px[x].g; }
            w.R = sr / n; w.Bm = sb / n;
            for (int x = a; x <= b; x++) w.Rdev = std::max(w.Rdev, std::fabs(px[x].r - w.R));
            double den = n * sxx - sx_ * sx_;
            double k = den != 0 ? (n * sxy - sx_ * sy) / den : 0, q = (sy - k * sx_) / n;
            double res = 0;
            for (int x = a; x <= b; x++) res = std::max(res, std::fabs(px[x].g - (k * x + q)));
            w.g0 = k * l + q; w.g1 = k * r + q; w.gres = res;
            rows.push_back(w);
        }
        if (rows.empty()) { err("field %d: no picture", fi); continue; }
        // picture size
        int pw = rows[rows.size() / 2].r - rows[rows.size() / 2].l + 1;
        if (std::abs(pw - (int)c.x_size) > 2 * (int)(c.x_rpt + 1) + 2) err("field %d: picture %d px wide (x_size %u)", fi, pw, c.x_size);
        if ((int)rows.size() != (int)c.y_size && std::abs((int)rows.size() - (int)c.y_size) > 1) err("field %d: %zu picture rows (y_size %u)", fi, rows.size(), c.y_size);
        // every row spans the same columns
        {
            int bad = 0;
            Row &m = rows[rows.size() / 2];
            for (size_t ri = 0; ri < rows.size(); ri++)
                if (std::abs(rows[ri].l - m.l) > (int)c.x_rpt + 1 || std::abs(rows[ri].r - m.r) > (int)c.x_rpt + 1) {
                    if (bad < 3) err("field %d row %zu: picture columns %d..%d (row %zu: %d..%d)", fi, ri, rows[ri].l, rows[ri].r, rows.size() / 2, m.l, m.r);
                    bad++;
                }
        }
        // B: one input frame per field
        double bsum = 0; double bmin = 1e9, bmax = -1e9;
        for (auto &w : rows) { bsum += w.Bm; bmin = std::min(bmin, w.Bm); bmax = std::max(bmax, w.Bm); }
        double bm = bsum / rows.size();
        if (bmax - bmin > 6) err("field %d: B not uniform (%.1f..%.1f): rows from different frames", fi, bmin, bmax);
        int code = (int)lround((bm - 40) / 25.0);
        if (std::fabs(bm - frame_b(code)) > 4) err("field %d: B %.1f is no frame code", fi, bm);
        fcode.push_back(code);
        // R per row vs block codes, G linearity
        double lpr = (double)c.lpn / c.lpd;
        int bad_r = 0, bad_g = 0, bad_dev = 0;
        for (size_t ri = 0; ri < rows.size(); ri++) {
            Row &w = rows[ri];
            // possible input line span of the row, in row units: +-2.5 rows
            double rr = (double)ri;
            long b0 = (long)floor((rr - 2.5 - 2.0 / lpr) / 8.0), b1 = (long)floor((rr + 2.5 + 2.0 / lpr) / 8.0);
            int mn = 999, mx = -1;
            for (long bb = b0; bb <= b1; bb++) { mn = std::min(mn, code_of_block(bb)); mx = std::max(mx, code_of_block(bb)); }
            bool single = (b0 == b1);
            double tol = 4;
            if (!pat2 && (single ? std::fabs(w.R - mn) > tol : (w.R < mn - tol || w.R > mx + tol))) {
                if (bad_r < 3) err("field %d row %zu: R %.1f, expected %s %d..%d", fi, ri, w.R, single ? "=" : "in", mn, mx);
                bad_r++;
            }
            if (w.Rdev > 6) { if (bad_dev < 2) err("field %d row %zu: R varies along the row (%.1f)", fi, ri, w.Rdev); bad_dev++; }
            if (w.gres > 4) { if (bad_g < 3) err("field %d row %zu: G not linear (residual %.1f)", fi, ri, w.gres); bad_g++; }
        }
        if (pat2) {
            // rows evenly spaced in the input: constant R step (3 per input
            // line) away from the sawtooth wraps
            double st = 3.0 * lpr, mg = 3.0 * (2.5 * lpr + 1.5);
            auto ok = [&](double v) { return v > 20 + mg && v < 209 - mg; };
            int bad = 0;
            for (size_t ri = 0; ri + 1 < rows.size(); ri++) {
                double a = rows[ri].R, b = rows[ri + 1].R;
                if (!ok(a) || !ok(b) || b < a) continue;
                // nearest line (line blending off) with a non-integer ratio:
                // steps of floor / ceil lines per row
                bool nn = (c.lpn % c.lpd) && (c.opts.find("VBOFF=1") != std::string::npos);
                double d = b - a;
                bool good = nn ? (std::fabs(d - 3.0 * floor(lpr)) <= 1.6 || std::fabs(d - 3.0 * ceil(lpr)) <= 1.6) : (std::fabs(d - st) <= 1.6);
                if (!good) { if (bad < 3) err("field %d rows %zu-%zu: R step %.1f (expected %.1f): row from the wrong line", fi, ri, ri + 1, b - a, st); bad++; }
            }
            // field to field offset: 0 (same rows) or half a row (interlaced)
            std::vector<double> cr; for (auto &w : rows) cr.push_back(w.R);
            if (prevR.size() == cr.size()) {
                double sum = 0; int n = 0;
                for (size_t ri = 0; ri < cr.size(); ri++) if (ok(cr[ri]) && ok(prevR[ri]) && std::fabs(cr[ri] - prevR[ri]) < st) { sum += cr[ri] - prevR[ri]; n++; }
                double off = n ? sum / n : 0;
                if (verbose) printf("    field %d: offset to previous field %.2f (row step %.1f)\n", fi, off, st);
                // 0 (same rows), half a row (interpolated fields) or the whole
                // number of lines nearest to half a row (fields from single
                // lines of odd groups, e.g. 3 or 5 lines per row)
                double ao = std::fabs(off);
                double dmin = std::min(std::min(ao, std::fabs(ao - st / 2)),
                                       std::min(std::fabs(ao - 3.0 * floor(lpr / 2)), std::fabs(ao - 3.0 * ceil(lpr / 2))));
                if (dmin > 1.0) err("field %d: offset %.2f to the previous field (expected 0, %.1f, %.1f or %.1f)", fi, off, st / 2, 3.0 * floor(lpr / 2), 3.0 * ceil(lpr / 2));
            }
            prevR = cr;
        }
        // G at the picture edges (crop / position)
        {
            Row &w = rows[rows.size() / 2];
            double eg0 = 16 + 200.0 * c.x_start_lb / H_ACT, eg1 = 16 + 200.0 * (c.x_start_lb + (double)c.x_size / (c.x_rpt + 1)) / H_ACT;
            if (verbose) printf("    field %d: rows %zu, px %d..%d, G %.1f..%.1f (exp %.1f..%.1f), B %.1f, mid=%d\n", fi, rows.size(), w.l, w.r, w.g0, w.g1, eg0, eg1, bm, F.mid);
            if (std::fabs(w.g0 - eg0) > 6 || std::fabs(w.g1 - eg1) > 6) err("field %d: G %.1f..%.1f at the edges, expected %.1f..%.1f", fi, w.g0, w.g1, eg0, eg1);
        }
        checked++;
    }
    // consecutive frames
    for (size_t i = 1; i < fcode.size(); i++) {
        int step = (c.ilo == "I" && !c.il) ? 1 : 1;
        if (((fcode[i] - fcode[i - 1]) % 7 + 7) % 7 != step) err("fields %zu-%zu: frame codes %d -> %d (dropped/repeated frame)", i - 1, i, fcode[i - 1], fcode[i]);
    }
    if (resync_events) err("%d resyncs after the warm-up", resync_events);
    if (checked < 2) err("only %d fields checked (%d captured)", checked, nf);
    printf("%-3d %-11s %-11s %s slots=%-2u stride=%-4u %s fields=%d checked=%d -> %s\n", c.idx, c.src.c_str(), c.out.c_str(), c.rgb ? "RGB" : "422", c.slots, c.stride,
           c.opts.c_str(), nf, checked, errors ? "FAIL" : "ok");
    delete t;
    return errors ? 1 : 0;
}
