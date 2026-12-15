Changelog
=========

v1.8
----

### Improved
- 1024x768 and 1280x960: stored in RGB 4:4:4 instead of YCbCr 4:2:2
  (full color resolution), like 480p, 640x480, 576p and 1280x1024.
- Larger line buffer (8704 words instead of 8192) and blend accumulator
  (1024 units instead of 768), from M9K memory freed by a smaller CPU
  instruction cache (1 way of 2 KB instead of 2 ways of 2 KB). Idea by
  Markus Hiienkari, creator of the OSSC.

### Fixed
- Menu too narrow on the test pattern shown at boot (no source selected).

v1.7
----

### Improved
- 1280x1024: stored in RGB 4:4:4 instead of YCbCr 4:2:2 (full color
  resolution: colored details 1 pixel wide keep their color). The flicker
  filter works as before.

v1.6.2
------

### Fixed
- Test pattern input: changes to "Test pattern", "CSync on HSYNC" and
  "HDMI range" now apply right away (before, they only took effect after
  selecting another input).

v1.6.1
------

### Fixed
- 480p / 640x480 Wide: shimmer on horizontal motion. The ADC took 1392 /
  1456 samples per line, not an integer ratio of the source pixels. Now
  480p is sampled at the source pixel clock (as Full 16:9 / Center 4:3)
  and each stored pixel is the exact average of 3 source pixels (240
  pixels); 640x480 takes 1280 samples per line, 4 averaged (256 pixels,
  2.5 source pixels each, the pattern repeating every 5). Slightly softer,
  and the line buffer timing margin is about 3 times larger. Content that
  is itself scaled (e.g. 256 pixels shown on 512) can still shimmer a
  little: its pixels are not a multiple of the stored ones.

v1.6
----

### New
- "Format" (was "HD format") also for 480p, 640x480 and 576p, for
  anamorphic 16:9 sources: Center 4:3 shows the middle 3/4 of the width
  (540 / 480 pixels) at the full width, full resolution; Wide (480p and
  640x480) shows the whole picture letterboxed in 160 lines (3 input lines
  each, aspect ratio 2:1 instead of 16:9), 292 / 290 pixels (4 ADC samples
  averaged), with ~5ms of delay (as 720p Wide, the line buffer absorbs the
  rows written over the whole frame and read in 160 lines). 576p has no
  Wide (192 rows would need more line buffer rows than available): it shows
  Full. The 2nd button cycles the formats for these sources too.

### Changed
- 480i from 3 input lines per output line (720p Full 16:9 / Center 4:3,
  1024x768, 480p / 640x480 Wide) with "Line blending" On: both fields are
  now a weighted mix of 2 lines, field A = 3/4 of line 0 + 1/4 of line 1,
  field B = 1/4 of line 1 + 3/4 of line 2 (was line 0 alone / the average
  of lines 1-2), so the two fields are equally sharp. With "Line blending"
  Off, or the flicker filter on, unchanged.
- Output PLL: VCO at most 1250MHz (was 1300MHz, the datasheet maximum).
  Same output timings; only the PLL dividers change, with some Width
  values (480p / 640x480 Wide, 576p, 1080p Center 4:3).
- Full resolution 4:2:2 modes store an even number of pixels (640x480
  Wide: 290 instead of 291).

### Fixed
- 640x480 Wide 480i: cyclic disturbance (stable, then more and more torn
  lines at the top, then stable again): the output PLL ran at 1278MHz,
  too close to its limit.
- With "Line phase" > 0, the last row could use lines after the active
  picture that were not captured (720p, 480p, 640x480, 576p, 1280x960 and
  1080p Wide): up to 4 blank lines after the active ones are now captured.

v1.5
----

### New
- 1024x768 input (60Hz, VESA standard timing 1344x806): 240p and 480i,
  3 lines per output line, the 960x720 center window (32 pixels and 24
  lines cropped per side), full resolution.
- 1280x1024 input (60Hz, VESA standard timing 1688x1066): 240p and 480i,
  4 lines per output line, the 960 center lines, 2 samples averaged.
- "Flicker filter" also for HD and PC sources with 480i output: each field
  line averages more input lines (1080p Full / Center 4:3, 1280x1024,
  1280x960, 720p Wide: 3 lines at levels 1-2, 4 at levels 3-4, instead of
  2; 720p and 1024x768: 3 lines in field A, 2 in field B, one strength), the
  two fields staying half an output line apart. The last field B line may
  use the first lines after the active picture (blank: it gets a bit
  darker); with no lines left (720p "Line phase" 2, 720p Wide phases 2-3,
  1280x960 phases 1-3) the filter is off.
- 2nd button on the OSSC: short press = 240p / 480i, long press (1 second)
  = next HD format (Full 16:9 / Center 4:3 / Wide). It changed the scanline
  mode, not available in this firmware. Like the menu changes, not saved
  until "Save settings".

### Changed
- Output PLL: VCO at least 650MHz (was 600MHz, the datasheet minimum), for
  more margin. Same output timings; only the PLL multipliers change, with
  some Width values (480i from 1080p / 720p Center 4:3 and Wide, 1024x768,
  480p, 640x480; 576i from 576p; 240p from 480p).

v1.4
----

### New
- "HDMI range" menu option: Full (0-255), Limited (16-235), Limited
  (16-255), as the MiSTer's Direct Video options. The FPGA scales the RGB
  values sent to the HDMI transmitter (every output, menu and test pattern
  included); the AVI InfoFrame signals limited range for both limited
  choices. Settings saved with older versions start with Full.
- "Test pattern" menu option (last item): Gray (the stock pattern), Grid,
  Monoscope, RGB, for the 15kHz test pattern shown at start, with no sync or
  an unsupported input. Generated by the FPGA; not saved (Gray at start).
  - Grid: 16x12 square cells on a 4:3 screen, centre dots (geometry,
    convergence)
  - Monoscope: circles (round on a correctly adjusted 4:3 screen), color
    bars, sharpness gratings, gray steps, RGB blocks
  - RGB: red, green, blue and white ramps and steps


v1.3
----

### New
- 1280x960 input (60Hz, VESA standard timing 1800x1000): 240p and 480i,
  4 lines per output line (exactly 240 rows: ideal for 320x240 content
  scaled x4), 640 pixels.
- 1080p Wide is now 216p: 1080 -> 216 lines (5 per output line) with the
  whole width, 480 pixels (4 averaged), squeezed horizontally (aspect ratio
  not kept). More detail than the 180p mode it replaces; "HD format" has one
  Wide choice (720p: 180p, 1080p: 216p).
- H. / V. position also for 15kHz sources in passthrough (240p, 480i,
  480i -> 240p): the picture moves without being changed; past the porch
  limits the edges are cropped (moving down keeps the source's vertical
  front porch, so the display keeps its sync).
- Menu: "480i input" is now "15kHz input", "480i filter" is now "Flicker
  filter".

### Fixed
- 4-line blending was 1 low on odd values (rounding).

### Internal
- Line buffer RAM output registered (output clock timing margin).
- README: HDMI-to-VGA DAC compatibility note; 50Hz HD sources not supported.


v1.2
----

### New
- 1080p Wide (180p): the whole 16:9 picture letterboxed, 1848x1080 -> 308x180
  (6x6 pixel average; with line blending the 4 middle lines of each group of
  6), 240p and 480i output. "HD format" now offers Wide for 1080p too.
- 576p input (50Hz): 288p (310–314 lines, 15.5–15.7kHz) and 576i output,
  every source pixel sampled as for 480p, optional flicker filter in 576i.
- 576i -> 288p ("480i input" set to 240p) verified on hardware (PS2).

### Internal
- 6-sample horizontal box filter and groups of up to 6 input lines in the
  FPGA line buffer.


v1.1
----

### New
- 1080p input (60Hz), 240p and 480i output, 4 input lines per output line:
  - Full 16:9: the 1708x960 center window (~89% of the picture), squeezed to 4:3
  - Center 4:3: the 1280x960 center window
  - best with sources scaled x4 vertically (integer scaling)
- "480i input" menu option: 480i sources can be shown as 240p, with both
  fields on the same scanlines (no interlacing). Passthrough remains the
  default. PAL (576i -> 288p) is not tested yet.
- "480i filter" menu option (Off, 1–4): flicker filter for 480p and 640x480
  sources with 480i output. Each field line is mixed with the lines above and
  below (weights a, 1-2a, a; level 4 = 1/4, 1/2, 1/4).
- Component input (YPbPr) verified.

### Changed
- "720p format" renamed to "HD format" (applies to 720p and 1080p; Wide is
  720p only, 1080p uses Full 16:9).
- Output line rate limits narrowed to 14.8–16.0kHz; the hardware watchdog
  now trips at 16.4kHz (was 16.9kHz).
- The LCD shows `DS vX.Y 15kHz` at start.

### Fixed
- Wide (180p): the sampling phase was spread over the 4-sample group and
  sampled on the pixel edges, causing shimmer on motion.
- Line buffer timing: the read/write window is now checked at the first and
  the last row, needed when the input is written faster than it is read
  (1080p).

### Internal
- Capture logic pipelined for the 148.5MHz 1080p pixel clock (capture side
  constrained at 150MHz).


v1.0
----

First release.

- Inputs (VGA, ~60Hz): 1280x720p, 720x480p, 640x480p
- Outputs: 240p (260–264 lines, 15.6–15.9kHz) or 480i (525 lines), frame
  locked to the input
- 720p formats: Full 16:9 (squeezed), Center 4:3, Wide (180p letterbox)
- Full resolution sampling with an exact output clock ratio (smooth
  horizontal scrolling); 480p / 640x480 stored in full RGB
- Composite sync on HSYNC for SCART: Off (H+V), XOR, AND, Standard
  (equalizing pulses and serrated vsync)
- Line blending, line phase, adjustable width and position, manual 480p /
  640x480 input selection
- 15kHz-only output: computed modes, 15.73kHz test pattern fallback and an
  FPGA hardware watchdog
- Runs from the secondary firmware slot; own settings sector, independent of
  the official firmware and profiles
