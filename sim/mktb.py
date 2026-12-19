import sys,re
R,O=sys.argv[1],sys.argv[2]
s=open(R+'/rtl/ossc.v').read()
dec=s[s.index('wire [31:0] misc_config_fe'):s.index('wire pll_clkout')]
glue=s[s.index('// TVP7002 RGB digitizer'):]
glue=glue[:glue.index(');', glue.index('tvp7002_frontend u_tvp_frontend'))+2]
dec='\n'.join(l for l in dec.split('\n') if not l.startswith('wire [7:0] ds_resync_cnt;'))
sc=s[s.index('scanconverter #('):]
sc=sc[:sc.index('\n);', 0)+3]
tb='''`timescale 1ns/1ps
module tb_top (
    input TVP_PCLK_i, input pll_out, input clk27, input reset_n,
    input [7:0] TVP_R_i, input [7:0] TVP_G_i, input [7:0] TVP_B_i,
    input TVP_HS_i, input TVP_VSYNC_i,
    input [31:0] hv_in_config, input [31:0] hv_in_config2, input [31:0] hv_in_config3,
    input [31:0] hv_out_config, input [31:0] hv_out_config2, input [31:0] hv_out_config3,
    input [31:0] xy_out_config, input [31:0] xy_out_config2, input [31:0] misc_config,
    input [31:0] sl_config, input [31:0] sl_config2, input [31:0] sl_config3,
    input use_pll,
    output [7:0] R_sc, output [7:0] G_sc, output [7:0] B_sc,
    output HSYNC_sc, output VSYNC_sc, output DE_sc, output CSYNC_sc,
    output resync_strobe_i, output [7:0] ds_resync_cnt, output TVP_fe_frame_change_o, output clk_out_o
);
wire TVP_SOG_i = TVP_HS_i;
wire TVP_HSYNC_i = TVP_HS_i;
wire tvp_vsync_type = 1'b1;
wire sys_reset_n = reset_n;
wire hw_reset_n = reset_n;
wire enable_sc = 1'b1;
wire lt_active = 1'b0;
wire [1:0] lt_mode_synced = 2'h0;
wire clkmux_clkout = use_pll ? pll_out : TVP_PCLK_i;
assign clk_out_o = clkmux_clkout;
wire [7:0] lumacode_addr; wire lumacode_rden;
wire [11:0] xpos_sc; wire [10:0] ypos_sc; wire [3:0] x_ctr_shmask, y_ctr_shmask;
wire PCLK_sc;
reg [7:0] TVP_R, TVP_G, TVP_B;
reg TVP_HS, TVP_VS, TVP_FID;
reg TVP_VS_sync1_reg, TVP_VS_sync2_reg;
reg TVP_SOG_sync1_reg, TVP_SOG_sync2_reg, TVP_SOG_prev;
reg TVP_HSYNC_sync1_reg, TVP_HSYNC_sync2_reg;
reg TVP_VSYNC_sync1_reg, TVP_VSYNC_sync2_reg;
'''+dec+'\n'+glue+'\nassign TVP_fe_frame_change_o = TVP_fe_frame_change;\n'+sc+'\nendmodule\n'
open(O,'w').write(tb)
