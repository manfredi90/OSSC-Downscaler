// Official firmware video path: source hsync / vsync -> TVP7002 PLL model ->
// tvp7002_frontend -> scanconverter with its 2-line buffer -> HDMI timing.
// X=0: output clock = TVP7002 clock x MULT (stock); X=1: 27MHz x M/(N*C) with
// the phase steps of pll_trim.v, closed loop. Picture lines are tagged with
// their frame and line number.
`timescale 1ns/1fs
module tb;
integer X, LP, LINES, IL, SH, HSW, PHT, MULT, PN, PM, PC, FF0, FF, HI1, HI2, HI3, HO1, HO2, HO3, XY1, XY2, NF, EVF, EVPH, DRIFT, SEED, JIT;
real T27, tline, tshort, tstep;
integer f;
reg [8*200:1] fn;
initial begin
    if (!$value$plusargs("X=%d", X)) X = 0; if (!$value$plusargs("LP=%d", LP)) LP = 0; if (!$value$plusargs("LINES=%d", LINES)) LINES = 262;
    if (!$value$plusargs("IL=%d", IL)) IL = 0; if (!$value$plusargs("SH=%d", SH)) SH = 0; if (!$value$plusargs("HSW=%d", HSW)) HSW = 4700;
    if (!$value$plusargs("PHT=%d", PHT)) PHT = 1716; if (!$value$plusargs("MULT=%d", MULT)) MULT = 1; if (!$value$plusargs("N=%d", PN)) PN = 1;
    if (!$value$plusargs("M=%d", PM)) PM = 25; if (!$value$plusargs("C=%d", PC)) PC = 25; if (!$value$plusargs("FF0=%d", FF0)) FF0 = 0; if (!$value$plusargs("FF=%d", FF)) FF = 0;
    if (!$value$plusargs("HI1=%d", HI1)) ; if (!$value$plusargs("HI2=%d", HI2)) ; if (!$value$plusargs("HI3=%d", HI3)) ; if (!$value$plusargs("HO1=%d", HO1)) ;
    if (!$value$plusargs("HO2=%d", HO2)) ; if (!$value$plusargs("HO3=%d", HO3)) ; if (!$value$plusargs("XY1=%d", XY1)) ; if (!$value$plusargs("XY2=%d", XY2)) ;
    if (!$value$plusargs("NF=%d", NF)) NF = 60; if (!$value$plusargs("EVF=%d", EVF)) EVF = 0; if (!$value$plusargs("EVPH=%d", EVPH)) EVPH = 0;
    if (!$value$plusargs("DRIFT=%d", DRIFT)) DRIFT = 0; if (!$value$plusargs("JIT=%d", JIT)) JIT = 0;
    if ($value$plusargs("OUT=%s", fn)) f = $fopen(fn, "w"); else f = $fopen("out.txt", "w");
    T27 = 1000.0/27.0; tline = T27*LP/65536.0; tshort = T27*SH/65536.0; tstep = T27*PN/(8.0*PM);
end
reg clk27 = 0;
always #(500.0/27.0) clk27 = ~clk27;

// ---- source: hsync falling edges, vsync (raw type), frame / field / line numbers
reg hs = 1, vs = 1;
integer frame = 0, line = 0;      // current source line, 1..LINES
realtime t_hs = 0, t_next;
event src_line;
real jn;
initial begin
    #1000;
    t_next = $realtime;
    forever begin
        line = line + 1;
        if (line > LINES) begin line = 1; frame = frame + 1; if (EVF > 0 && frame == EVF) begin t_next = t_next + EVPH*T27; #(EVPH*T27); tline = tline*(1.0 + DRIFT*1e-6); end end
        t_hs = $realtime; hs = 0; -> src_line;
        fork
            begin #(HSW) hs = 1; end
            // vsync: 100ns after the hsync edge of line 1 (field B: half a line later)
            begin if (line == 1) begin #100 vs = 0; end else if (line == 4) begin #100 vs = 1; end
                  if (IL && line == (LINES+1)/2) begin #(tline/2) vs = 0; end else if (IL && line == (LINES+1)/2 + 3) begin #(tline/2) vs = 1; end end
        join_none
        t_next = t_next + tline - (((line == 240) && frame[0]) ? tshort : 0.0);
        jn = (JIT > 0) ? ($itor($urandom_range(2*JIT, 0)) - JIT)*0.001 : 0.0;     // hsync noise, ps
        #(t_next + jn - $realtime);
        if (frame >= NF) begin $fclose(f); $finish; end
    end
end

// ---- TVP7002 PLL model: line locked sampling clock (2nd order, ~10 lines)
reg pclk = 0;
real tpc = 0, tl_est = 0, e;
integer hc = 0;
realtime t_h0 = 0;
reg tvp_hs = 1, lockd = 0;
always @(src_line) begin
    if (tl_est == 0) tl_est = tline;
    if (!lockd) begin e = 0; end
    else begin e = t_hs - t_h0; if (e > tl_est/2) e = e - tl_est; else if (e < -tl_est/2) e = e + tl_est; end
    tl_est = tl_est + 0.01*e;
    tpc = (tl_est + 0.15*e)/PHT;
end
initial begin wait (tpc > 0); forever begin #(tpc/2) pclk = 1; #(tpc/2) pclk = 0; end end
always @(posedge pclk) begin
    if (hc == PHT-1) begin hc <= 0; tvp_hs <= 0; t_h0 = $realtime; lockd <= 1; end
    else begin hc <= hc + 1; if (hc == 40) tvp_hs <= 1; end
end
// picture: frame / line tag of the current source line
reg [7:0] Ri, Gi, Bi;
integer sl = 0, sf = 0;
always @(posedge pclk) if (hc == 30) begin sl <= line; sf <= frame; end
wire [23:0] tag = {sf[12:0], sl[10:0]};
always @(posedge pclk) {Ri, Gi, Bi} <= tag;

reg vs1 = 1, vs2 = 1, hs1 = 1, hs2 = 1, hs3 = 1, mh1 = 1, mh2 = 1, mv1 = 1, mv2 = 1;
always @(posedge pclk) begin vs1 <= vs; vs2 <= vs1; hs1 <= hs; hs2 <= hs1; hs3 <= hs2; end
always @(posedge clk27) begin mh1 <= hs; mh2 <= mh1; mv1 <= vs; mv2 <= mv1; end
wire [7:0] Rp, Gp, Bp; wire DEp, dvp, il, fc; wire [10:0] xp, yp, vt; wire [19:0] pcf; wire sa;
tvp7002_frontend fe (.PCLK_i(pclk), .CLK_MEAS_i(clk27), .reset_n(1'b1), .R_i(Ri), .G_i(Gi), .B_i(Bi), .HS_i(tvp_hs), .VS_i(vs2), .HSYNC_i(mh2), .VSYNC_i(mv2),
    .DE_i(1'b0), .FID_i(1'b0), .sogref_update_i(hs3 & ~hs2), .vsync_i_type(1'b1), .hv_in_config(HI1), .hv_in_config2(HI2), .hv_in_config3(HI3), .misc_config(32'h0), .lumacode_data(32'h0),
    .R_o(Rp), .G_o(Gp), .B_o(Bp), .DE_o(DEp), .datavalid_o(dvp), .interlace_flag(il), .xpos_o(xp), .ypos_o(yp), .vtotal(vt), .frame_change(fc), .pcnt_field(pcf), .sync_active(sa));

// ---- output clock
reg clko = 0;
real tpo, adj = 0, d;
wire pstep, pud;
wire signed [9:0] sync_lag;
reg signed [14:0] ff = 0;
reg en = 0;
initial begin
    wait (tpc > 0);
    forever begin
        // stock: FPGA PLL as a delay-less multiplier (high bandwidth), new: crystal
        tpo = (X == 1) ? T27*PN*PC/PM : tpc/MULT;
        d = adj; adj = 0;
        #(tpo/2 + d) clko = 1; #(tpo/2) clko = 0;
    end
end
always @(posedge pstep) adj = adj + (pud ? tstep : -tstep);
always @(posedge clk27) begin en <= (X == 1); ff <= (frame < 14) ? FF0[14:0] : FF[14:0]; end
pll_trim trim (.clk(clk27), .en(en), .ff(ff), .err(sync_lag), .phasestep(pstep), .phaseupdown(pud));

wire HSo, VSo, DEo, rs; wire [7:0] Ro, Go, Bo;
scanconverter #(.EMIF_ENABLE(0), .NUM_LINE_BUFFERS(2)) dut (.PCLK_CAP_i(pclk), .PCLK_OUT_i(clko), .reset_n(1'b1), .R_i(Rp), .G_i(Gp), .B_i(Bp), .HSYNC_i(1'b1), .VSYNC_i(1'b1),
    .DE_i(DEp), .FID_i(1'b0), .datavalid_i(dvp), .interlaced_in_i(il), .frame_change_i(fc), .xpos_i(xp), .ypos_i(yp), .h_in_active(HI1[23:12]),
    .hv_out_config(HO1), .hv_out_config2(HO2), .hv_out_config3(HO3), .xy_out_config(XY1), .xy_out_config2(XY2), .misc_config(32'h0), .sl_config(32'h0), .sl_config2(32'h0), .sl_config3(32'h0),
    .testpattern_enable(1'b0), .lb_enable(1'b1), .ext_sync_mode(1'b0), .ext_frame_change_i(1'b0), .ext_R_i(8'h0), .ext_G_i(8'h0), .ext_B_i(8'h0),
    .R_o(Ro), .G_o(Go), .B_o(Bo), .HSYNC_o(HSo), .VSYNC_o(VSo), .DE_o(DEo), .shmask_data(12'h0), .resync_strobe(rs), .xclk_mode(X[0]), .sync_lag(sync_lag),
    .lt_active(1'b0), .lt_mode(2'h0), .emif_br_clk(1'b0), .emif_br_reset(1'b0), .emif_rd_rdata(256'h0), .emif_rd_waitrequest(1'b0), .emif_rd_readdatavalid(1'b0), .emif_wr_waitrequest(1'b0));

// ---- log from frame 10 on
integer to = 0;
reg hso = 1, vso = 1, deo = 0, rsp = 0;
reg [23:0] q = 0;
integer nt = 0; reg [23:0] tfirst;
real pmin = 1e9, pmax = 0, tp0 = 0;
always @(posedge clko) if (frame >= 10) begin
    to <= to + 1; hso <= HSo; vso <= VSo; deo <= DEo; rsp <= dut.frame_change_resync;
    if (tp0 > 0) begin if ($realtime - tp0 < pmin) pmin = $realtime - tp0; if ($realtime - tp0 > pmax) pmax = $realtime - tp0; end
    tp0 = $realtime;
    if (hso & ~HSo) $fwrite(f, "H %0d %0.4f\n", to, $realtime);
    if (vso & ~VSo) $fwrite(f, "V %0d\n", to);
    if (dut.frame_change_resync & ~rsp) $fwrite(f, "R %0d %0d\n", to, frame);
    if (dut.frame_edge) $fwrite(f, "E %0d\n", dut.lag);
    // distinct tags of the picture of one line (black = outside the picture)
    if (DEo & ({Ro, Go, Bo} != 0)) begin
        if (nt == 0 || {Ro, Go, Bo} != q) begin nt = nt + 1; $fwrite(f, "L %0d %0d %0d %0d\n", to, nt, {Ro, Go, Bo} >> 11, {Ro, Go, Bo} & 2047); end
        q <= {Ro, Go, Bo};
    end
    if (~DEo) nt = 0;
end
// line buffer margins: how long after the write a word is read, and how long
// before the next write to the same word (>0 for both); sampled per word
real wlast [0:4095], rlast [0:4095], m_early = 1e9, m_late = 1e9;
reg [11:0] ra; integer k;
initial for (k = 0; k < 4096; k = k + 1) begin wlast[k] = 0; rlast[k] = 0; end
always @(posedge clko) if (frame >= 20 && dut.DE_pp[1]) begin
    ra = dut.linebuf_top_inst.genblk1.linebuf_rgb.rdaddress;
    rlast[ra] = $realtime;
    if ($realtime - dut.linebuf_top_inst.genblk1.linebuf_rgb.wt[ra] < m_early) m_early = $realtime - dut.linebuf_top_inst.genblk1.linebuf_rgb.wt[ra];
end
always @(posedge pclk) if (frame >= 20 && dut.linebuf_top_inst.genblk1.linebuf_wren) begin
    ra = dut.linebuf_top_inst.genblk1.linebuf_wraddr[11:0];
    if (rlast[ra] > 0 && $realtime - rlast[ra] < m_late) m_late = $realtime - rlast[ra];
end
always @(frame) if (frame == NF-1) $fwrite(f, "M %0.1f %0.1f %0.5f %0.5f %0d %0d\n", m_early, m_late, pmin, pmax, vt, pcf);
endmodule
