"""End cap for the fiber holder end blocks: covers the LEDs from the top,
the back and the sides, so only the light inside the fibers is visible.
Press-fits onto the end block. You need two, identical.
Print upside down (top face on the bed), in opaque black, no supports.
Lutopian Fan, 20 December 2026.
"""
import cadquery as cq

# --- end block dimensions (from fiber_holder.py) ------------------------------
W = 3 * 1000 / 60       # holder width = 3 LED pitches (50 mm)
BACK_T, CARD_T, LED_DEPTH, FRONT_T = 2.0, 1.0, 1.9, 1.5
RELIEF = 1.0
FLOOR = 2.0
H_END = 11.0            # end block height
CARD_PROUD = 1.0        # the strip sticks out 1 mm above the end block
END = BACK_T + CARD_T + LED_DEPTH + FRONT_T   # 6,4 mm

# --- cap ----------------------------------------------------------------------
T = 1.2                 # wall thickness
TOP_T = 1.6             # top plate thickness
FIT = 0.15              # clearance per side (increase if the fit is too tight)
POCKET_H = CARD_PROUD + 0.4    # recess above the slot for the strip
SKIRT_BOTTOM = 0.5      # the back stops just above the table
SIDE_BOTTOM = FLOOR     # the sides reach down to the bottom of the slot
NOTCH_X0 = BACK_T - 0.3                       # side notch for strip and wires
NOTCH_X1 = BACK_T + CARD_T + RELIEF + 0.6
OVER = 0.8              # the top overhangs slightly past the inner face of the end block

xi0, xi1 = -FIT, END + OVER                   # inner cavity (end block coordinates)
yi = W / 2 + FIT
xo0 = xi0 - T
yo = yi + T
z_top = H_END + POCKET_H + TOP_T

outer = (cq.Workplane("XY").box(xi1 - xo0, 2 * yo, z_top - SKIRT_BOTTOM,
                                centered=(False, True, False))
         .translate((xo0, 0, SKIRT_BOTTOM))
         .edges("|Z and <X").fillet(1.5 + T)
         .faces(">Z").edges("<X").fillet(1.0))

# cavity that wraps the end block
cap = outer.cut(cq.Workplane("XY").box(xi1 - xi0 + 1, 2 * yi, H_END - SKIRT_BOTTOM + 1,
                                       centered=(False, True, False))
                .translate((xi0, 0, SKIRT_BOTTOM - 1)))
# recess above the slot (the strip sticks out and the pads carry solder)
cap = cap.cut(cq.Workplane("XY").box(NOTCH_X1 - NOTCH_X0, 2 * yi, POCKET_H + 0.01,
                                     centered=(False, True, False))
              .translate((NOTCH_X0, 0, H_END)))
# shorter sides: they reach the bottom of the slot, the back reaches the table
for s in (-1, 1):
    cap = cap.cut(cq.Workplane("XY").box(xi1 - xi0 + 0.01, T + 1, SIDE_BOTTOM - SKIRT_BOTTOM + 0.01,
                                         centered=(False, True, False))
                  .translate((xi0, s * (yi + (T + 1) / 2 - 0.01), SKIRT_BOTTOM - 0.005)))
    # notch for strip and wires, open at the bottom
    cap = cap.cut(cq.Workplane("XY").box(NOTCH_X1 - NOTCH_X0, T + 1, H_END + POCKET_H - SKIRT_BOTTOM,
                                         centered=(False, True, False))
                  .translate((NOTCH_X0, s * (yi + (T + 1) / 2 - 0.01), SKIRT_BOTTOM - 0.01)))

# flipped for printing
cap_print = cap.rotate((0, 0, 0), (1, 0, 0), 180).translate((0, 0, z_top))
cq.exporters.export(cap_print, "end_cap.stl", tolerance=0.02, angularTolerance=0.1)
cq.exporters.export(cap_print, "end_cap.step")

# size check
bb = cap.val().BoundingBox()
print(f"cap {bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f} mm, valid: {cap.val().isValid()}")
