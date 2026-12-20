"""Test holder for 2 mm side-glow fibers lit from both ends by a WS2812B
60 LED/m strip (10 mm wide). Lutopian Fan, v7, 20 December 2026.

The strip is NOT cut: a 3-LED piece drops in from the top, standing on edge,
LEDs facing the fibers. The lanes follow the strip pitch (1000/60 mm) and each
LED slides into its own vertical channel, which locks the strip sideways. The
slot is open on both sides, so the strip and its wires can exit sideways.

Three lanes: 1, 2 and 3 fibers side by side in front of the same LED.
All dimensions in mm. Print flat, grooves facing up, no supports.
Set L = 160 for the shorter version (150 mm fibers).
"""
import cadquery as cq

# --- parameters --------------------------------------------------------------
L = 198.0              # overall length: 190 mm fibers, like the lit part of a fan rib
FIBER_D = 2.0          # fiber diameter
LANES = [1, 2, 3]      # number of side-by-side fibers per lane
FIBER_PITCH = 2.25     # spacing between side-by-side fibers (not tangent: seats overlap)
STRIP_W = 10.0         # strip width (its height when standing on edge)
LED_PITCH = 1000 / 60  # LED pitch on the strip (16.67 mm)
CARD_T = 1.0           # slot for the flexible PCB (0.3 mm + tape)
LED_H = 1.6            # height of the 5050 above the flex PCB
LED_W = 5.6            # vertical channel for the 5050 (5.0 + clearance)
LED_DEPTH = 1.9        # LED channel depth from the flex PCB face
RELIEF = 1.0           # continuous relief for capacitors and pads between LEDs
BACK_T = 2.0           # back wall (the strip rests on it)
FRONT_T = 1.5          # drilled front wall
FLOOR = 2.0            # floor under the strip
CLEAR = 0.4            # diameter clearance in the groove
GUIDE_L = 8.0          # guide tube beyond the front wall
GUIDE_CLEAR = 0.3      # diameter clearance in the guide tube (printing shrinks holes)
GUIDE_WALL = 1.2
CLIP_EVERY = 25.0
CLIP_LEN = 4.0
CLIP_RISE = 0.38       # as a fraction of the diameter
CARD_PROUD = 1.0       # the strip sticks out above the end block, to pull it out

PITCH = LED_PITCH
W = PITCH * len(LANES)       # half a pitch of margin on each side
ZC = FLOOR + STRIP_W / 2               # fiber axis = LED center
END = BACK_T + CARD_T + LED_DEPTH + FRONT_T
H_END = FLOOR + STRIP_W - CARD_PROUD
FREE0, FREE1 = END + GUIDE_L, L - END - GUIDE_L
D = FIBER_D


def lane_y(i):
    return (i - (len(LANES) - 1) / 2) * PITCH


def fiber_ys(i):
    n = LANES[i]
    return [lane_y(i) + (k - (n - 1) / 2) * FIBER_PITCH for k in range(n)]


def xcyl(y, z, r, x0, length):
    return (cq.Workplane("YZ").center(y, z).circle(r)
            .extrude(length).translate((x0, 0, 0)))


def xbox(x0, length, y, wy, z0, hz):
    return (cq.Workplane("XY").box(length, wy, hz, centered=(False, True, False))
            .translate((x0, y, z0)))


# body
body = xbox(0, L, 0, W, 0, ZC).edges("|Z").fillet(1.5)
for x0 in (0.0, L - END):
    body = body.union(xbox(x0, END, 0, W, 0, H_END).edges("|Z").fillet(1.5))

# guide tubes (stadium shape around side-by-side fibers)
for i, n in enumerate(LANES):
    span = (n - 1) * FIBER_PITCH
    ro = (D + GUIDE_CLEAR) / 2 + GUIDE_WALL
    for x0 in (END - 0.5, FREE1):
        if n == 1:
            g = xcyl(lane_y(i), ZC, ro, x0, GUIDE_L + 0.5)
        else:
            g = (cq.Workplane("YZ").center(lane_y(i), ZC)
                 .slot2D(span + 2 * ro, 2 * ro).extrude(GUIDE_L + 0.5)
                 .translate((x0, 0, 0)))
        body = body.union(g)

# snap clips along the free section
for i, n in enumerate(LANES):
    k_n = int((FREE1 - FREE0) // CLIP_EVERY)
    start = FREE0 + ((FREE1 - FREE0) - (k_n - 1) * CLIP_EVERY) / 2
    wy = (n - 1) * FIBER_PITCH + D + 2.6
    for k in range(k_n):
        x = start + k * CLIP_EVERY - CLIP_LEN / 2
        c = xbox(x, CLIP_LEN, lane_y(i), wy, ZC, CLIP_RISE * D)
        body = body.union(c.edges("|X and >Z").fillet(0.4))

# bores and grooves, one per fiber (adjacent grooves merge into a lobed channel)
for i, n in enumerate(LANES):
    for y in fiber_ys(i):
        rg = (D + GUIDE_CLEAR) / 2
        body = body.cut(xcyl(y, ZC, rg, BACK_T, L - 2 * BACK_T))
        body = body.cut(xcyl(y, ZC, (D + CLEAR) / 2, FREE0, FREE1 - FREE0))
        body = body.cut(cq.Workplane("YZ").center(y, ZC).circle(rg)
                        .workplane(offset=1.0).circle(rg + 0.5).loft()
                        .translate((FREE0 - 1.0, 0, 0)))
        body = body.cut(cq.Workplane("YZ").center(y, ZC).circle(rg + 0.5)
                        .workplane(offset=1.0).circle(rg).loft()
                        .translate((FREE1, 0, 0)))

for side in (0, 1):
    x_card = BACK_T if side == 0 else L - BACK_T - CARD_T
    x_front = BACK_T + CARD_T if side == 0 else L - BACK_T - CARD_T - LED_DEPTH
    x_rel = BACK_T + CARD_T if side == 0 else L - BACK_T - CARD_T - RELIEF
    # continuous strip slot, open at the top and on both sides
    body = body.cut(xbox(x_card, CARD_T, 0, W + 2, FLOOR, 20))
    # continuous relief in front of the strip (capacitors, pads, wires)
    body = body.cut(xbox(x_rel, RELIEF, 0, W + 2, FLOOR, 20))
    # one vertical channel per LED: locks the strip sideways
    for i in range(len(LANES)):
        body = body.cut(xbox(x_front, LED_DEPTH, lane_y(i), LED_W, FLOOR, 20))

body = cq.Workplane("XY").add(max(body.solids().vals(), key=lambda s: s.Volume())).clean()
print("valid:", body.val().isValid())
cq.exporters.export(body, f"fiber_holder_{int(L)}mm.step")
cq.exporters.export(body, f"fiber_holder_{int(L)}mm.stl",
                    tolerance=0.02, angularTolerance=0.1)

bb = body.val().BoundingBox()
print(f"size {bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f} mm, fiber axis at {ZC:.1f} mm")
print(f"fiber length (tip touching the LED): {L - 2 * (BACK_T + 0.3 + LED_H):.1f} mm")
