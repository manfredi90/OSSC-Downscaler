//
// Fine trim of the FPGA PLL output clock.
//
// When the output clock is generated from the 27MHz crystal it follows the
// source by dynamic phase steps of the PLL output, 1/8 of a VCO period each
// (100-190ps), spread evenly in time: a frequency offset of a few hundred ppm
// while every output line and every output frame keeps the same length.
//
//   steps per clk = (ff + 4 * err) / 65536,  positive = faster output
//
// ff: from the CPU, the offset computed from the measured source frame period.
// err: lag of the output at the last input frame start, output clocks
// (positive = late), from the scan converter; it changes once per frame and
// is read from another clock domain (a value caught while changing lasts one
// clock: at most one step out of place, taken back by the next frames).
// |ff| <= 9800 (software) and |err| <= 511: steps at least 5 clocks apart
// (3 high, 2 low).
//
module pll_trim (
    input clk,                      // = scanclk of the PLL
    input en,
    input signed [14:0] ff,
    input signed [9:0] err,
    output reg phasestep,
    output reg phaseupdown          // 1 = up: output edges later (slower)
);

reg signed [14:0] rate = 15'sd0;
reg [15:0] acc = 16'h0;
reg [2:0] ctr = 3'h0;
wire [16:0] sum = {1'b0, acc} + {1'b0, rate[14], rate};
wire step = sum[16] ^ rate[14];     // carry (positive rate) / borrow (negative)

initial phasestep = 1'b0;
initial phaseupdown = 1'b0;

always @(posedge clk) begin
    rate <= en ? (ff + $signed({{3{err[9]}}, err, 2'b00})) : 15'sd0;
    acc <= sum[15:0];
    if (ctr != 3'h0) begin
        ctr <= ctr - 1'b1;
        phasestep <= (ctr > 3'h2);
    end else if (step) begin
        ctr <= 3'h4;
        phasestep <= 1'b1;
        phaseupdown <= rate[14];
    end
end

endmodule
