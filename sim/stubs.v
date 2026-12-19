`timescale 1ns/1ps
// behavioral models of the Altera megafunctions used by the scan converter
module altsyncram #(
    parameter address_aclr_b = "NONE", address_reg_b = "CLOCK1", clock_enable_input_a = "NORMAL",
    parameter clock_enable_input_b = "NORMAL", clock_enable_output_b = "NORMAL", intended_device_family = "",
    parameter lpm_type = "altsyncram", numwords_a = 256, numwords_b = 256, operation_mode = "DUAL_PORT",
    parameter outdata_aclr_b = "NONE", outdata_reg_b = "CLOCK1", power_up_uninitialized = "FALSE",
    parameter widthad_a = 8, widthad_b = 8, width_a = 32, width_b = 32, width_byteena_a = 1,
    parameter read_during_write_mode_mixed_ports = "DONT_CARE", ram_block_type = "AUTO", init_file = "UNUSED",
    parameter clock_enable_input_c = "NORMAL"
) (
    input [widthad_a-1:0] address_a, input [widthad_b-1:0] address_b,
    input clock0, input clock1, input clocken0, input clocken1, input clocken2, input clocken3,
    input [width_a-1:0] data_a, input wren_a, output [width_b-1:0] q_b, output [width_a-1:0] q_a,
    input aclr0, input aclr1, input addressstall_a, input addressstall_b, input byteena_a, input byteena_b,
    input [width_b-1:0] data_b, output [2:0] eccstatus, input rden_a, input rden_b, input wren_b
);
    reg [width_a-1:0] mem [0:numwords_a-1];
    reg [widthad_b-1:0] ab;
    reg [width_b-1:0] qr;
    integer i;
    initial begin
        for (i=0; i<numwords_a; i=i+1) mem[i] = {width_a{1'b0}};
        ab = 0; qr = 0;
    end
    always @(posedge clock0) if (clocken0 && wren_a && (address_a < numwords_a)) mem[address_a] <= data_a;
    always @(posedge clock1) if (clocken1) begin
        ab <= address_b;
        qr <= (ab < numwords_b) ? mem[ab] : {width_b{1'b0}};
    end
    assign q_b = qr;
    assign q_a = 0;
    assign eccstatus = 0;
endmodule

module lpm_mult_8x5_9 (input clock, input [7:0] dataa, input [4:0] datab, output reg [8:0] result);
    wire [12:0] p = dataa * datab;
    always @(posedge clock) result <= p[12:4];
endmodule
module lpm_mult_sl (input clock, input [7:0] dataa, input [7:0] datab, output reg [7:0] result);
    wire [15:0] p = dataa * datab;
    always @(posedge clock) result <= p[15:8];
endmodule
