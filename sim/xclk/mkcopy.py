# copies of the RTL for the simulator: unpacked array initializers (scanline
# strengths) removed, tri nets and vendor primitives left out (stubs.v)
import re
s = open('../../rtl/scanconverter.v').read()
s = re.sub(r"= '\{sl_config[^}]*\};", ";", s)
s = s.replace("wire bfi_frame;", "reg bfi_frame;")
open('sc_sim.v', 'w').write(s)
s = open('../../rtl/tvp7002_frontend.v').read()
s = s.replace("wire [2:0] LC_SAMPLES;", "reg [2:0] LC_SAMPLES;").replace("output [7:0] lumacode_addr", "output reg [7:0] lumacode_addr").replace("output lumacode_rden", "output reg lumacode_rden")
open('fe_sim.v', 'w').write(s)
