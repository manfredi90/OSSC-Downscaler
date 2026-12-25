// line buffer RAM (2 x 2048) that logs when each word was written
module linebuf (input [23:0] data, input [11:0] rdaddress, input rdclock, input rdclocken, input [11:0] wraddress, input wrclock, input wrclocken, input wren, output reg [23:0] q);
reg [23:0] mem [0:4095] /* verilator public */;
realtime wt [0:4095];
reg [23:0] d1; reg [11:0] a1, r1; reg we1 = 0;
always @(posedge wrclock) begin d1 <= data; a1 <= wraddress; we1 <= wren; if (we1) begin mem[a1] <= d1; wt[a1] = $realtime; end end
always @(posedge rdclock) begin r1 <= rdaddress; q <= mem[r1]; end
endmodule
module videogen (input pclk, input [11:0] xpos, input [10:0] ypos, output [7:0] R_out, output [7:0] G_out, output [7:0] B_out);
assign R_out = 0; assign G_out = 0; assign B_out = 0;
endmodule
module lpm_mult_8x5_9 (input clock, input [7:0] dataa, input [4:0] datab, output [8:0] result);
assign result = 0;
endmodule
module lpm_mult_sl (input clock, input [7:0] dataa, input [7:0] datab, output [7:0] result);
assign result = 0;
endmodule
