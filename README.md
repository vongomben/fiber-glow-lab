# Fiber Glow Lab

Test bench for side-glow optical fibers lit from both ends by WS2812B LEDs.
3D-printable holder, Arduino serial firmware, and a p5.js Web Serial control page with audio-reactive modes.

**Control page:** open `index.html` from GitHub Pages in Chrome or Edge (Web Serial is not available in Firefox or Safari).

## Contents

| Path | What it is |
|---|---|
| `index.html` | Control page: side colors and levels, ramps, crossfade, single LEDs, four audio modes |
| `firmware/fiber_test/` | Arduino sketch, serial commands at 115200 baud |
| `cad/fiber_holder.py` | CadQuery script for the holder (set `L` for the length), plus STL/STEP |
| `cad/end_cap.py` | Light-blocking cap for the end blocks (print two), plus STL/STEP |

## Hardware

- 2 mm side-glow fibers, three lanes with 1, 2 and 3 fibers side by side.
- WS2812B strip, 60 LED/m, 10 mm wide. One uncut 3-LED piece at each end of the holder.
- Any Arduino-compatible board; tested target is a Seeed XIAO ESP32-S3. Set `LED_PIN` in the sketch.

LED layout (the second strip is chained after the first, data in at LED 4):

```
side A:  1   2   3
side B:  6   5   4
lane 1 = 1<->6, lane 2 = 2<->5, lane 3 = 3<->4
```

## Serial commands

Color is a name (`red`, `blue`, `white`, ...) or `r,g,b`. Side is `a`, `b` or `both`.

```
all <color> [%]              all LEDs
side <side> <color> [%]      one side
led <1-6> <color> [%]        one LED
lane <1-3> <color> [%]       one lane, both ends
bri <side> <%>               change brightness only
ramp <color> [side] [ms] [step%]
mix <colA> <%A> <colB> <%B>  colA on side A, colB on side B
xfade <colA> <colB> [ms] [step%]
gamma on|off
off | status | help
f<36 hex digits>             fast frame, no reply (used by the web page)
```

Any character stops a running ramp or crossfade.

## Printing

Holder: flat, grooves up, no supports. End caps: upside down, in opaque black.
Fiber length is printed by the script (190 mm with the default `L = 198`).

## License

MIT, see `LICENSE`.
