"""
Parametric CAD generation script for 2-Level Electrical Control Cabinet.
CRITICAL REVISION: Downward mounting ear fastening system with captured M3 hex nuts.

Components:
- MKS Gen L V1.0 controller board
- S-120-24 switching power supply
- AC-01A AC power inlet with integrated switch/fuse

Enclosure Coordinate System:
- X: Width / Length axis [-122.0, +122.0 mm] (244 mm total)
- Y: Depth axis [-59.0 (Front), +59.0 (Rear) mm] (118 mm total)
- Z: Height axis [0.0 (Bottom), 99.0 (Top) mm] (99 mm frame + 8 mm lids = 107 mm total)

Outputs:
- MAIN_ENCLOSURE_FRAME.step
- TOP_LID.step
- BOTTOM_LID.step
"""

from pathlib import Path
import build123d as bd

# ==============================================================================
# PARAMETERS
# ==============================================================================

# Wall & Structural Parameters
WALL_THICKNESS = 4.0
DIVIDER_THICKNESS = 4.0
LID_THICKNESS = 4.0
CORNER_RADIUS = 3.0

# Internal Cavity Dimensions
INTERNAL_WIDTH = 236.0   # X-axis
INTERNAL_DEPTH = 110.0   # Y-axis
LOWER_HEIGHT   = 45.0    # Z-axis (Lower compartment for S-120-24)
UPPER_HEIGHT   = 50.0    # Z-axis (Upper compartment for MKS Gen L & AC-01A)

# Total External Dimensions
EXTERNAL_WIDTH  = INTERNAL_WIDTH + 2 * WALL_THICKNESS  # 244.0 mm
EXTERNAL_DEPTH  = INTERNAL_DEPTH + 2 * WALL_THICKNESS  # 118.0 mm
FRAME_HEIGHT    = LOWER_HEIGHT + DIVIDER_THICKNESS + UPPER_HEIGHT  # 99.0 mm
TOTAL_HEIGHT    = FRAME_HEIGHT + 2 * LID_THICKNESS     # 107.0 mm

# Z-levels
Z_BOTTOM        = 0.0
Z_DIVIDER_BOT   = LOWER_HEIGHT                         # 45.0 mm
Z_DIVIDER_TOP   = Z_DIVIDER_BOT + DIVIDER_THICKNESS    # 49.0 mm
Z_TOP           = FRAME_HEIGHT                         # 99.0 mm

# Downward Mounting Ear Parameters (Four-Point Fastening System)
EAR_WIDTH       = 16.0   # Width along Y-axis
EAR_LENGTH      = 16.0   # Vertical extension from lid interface (Z-axis)
EAR_THICKNESS   = 3.5    # Thickness in X-axis (fits flush into frame wall rebate)
EAR_CORNER_RAD  = 3.0    # Rounded corner radius at ear tips
EAR_HOLE_DIA    = 3.3    # M3 clearance hole (+0.3 mm 3D print clearance)
EAR_CB_DIA      = 6.2    # Recessed counterbore diameter for M3 SHCS head
EAR_CB_DEPTH    = 2.0    # Counterbore depth (flush/recessed screw head)

# Coaxial Hole Centers (Y-coordinates: Left & Right walls near 4 corners)
EAR_Y_LOCATIONS = [-35.0, +35.0]
TOP_EAR_HOLE_Z  = Z_TOP - 8.0     # Z = 91.0 mm
BOT_EAR_HOLE_Z  = Z_BOTTOM + 8.0  # Z = 8.0 mm

# Captured M3 Hex Nut Parameters
NUT_ACROSS_FLATS = 5.7   # 5.5 mm nominal + 0.2 mm 3D print clearance
NUT_RADIUS_OUT   = NUT_ACROSS_FLATS / (2.0 * 0.8660254)  # ~3.29 mm
NUT_DEPTH        = 2.6   # 2.4 mm nominal nut thickness + 0.2 mm clearance
NUT_BOSS_WIDTH   = 16.0
NUT_BOSS_HEIGHT  = 16.0
NUT_BOSS_EXT     = 5.5   # Inward boss thickness to enclose the nut pocket

# S-120-24 Mounting & Placement
PSU_LENGTH = 199.0
PSU_WIDTH  = 97.5
PSU_HEIGHT = 37.8
PSU_X_LEFT = -INTERNAL_WIDTH / 2.0 + 31.0  # -87.0 mm (31mm left wiring space)
PSU_X_HOLE1 = PSU_X_LEFT + 62.0            # -25.0 mm
PSU_X_HOLE2 = PSU_X_LEFT + 182.0           # +95.0 mm
PSU_Y_HOLE1 = -36.75
PSU_Y_HOLE2 = +43.25
PSU_STANDOFF_HEIGHT = 3.7
PSU_STANDOFF_DIA = 8.0

# MKS Gen L Mounting & Placement
MKS_X_CENTER = +57.0
MKS_Y_CENTER = -11.0
MKS_STANDOFF_HEIGHT = 8.0
MKS_STANDOFF_DIA = 7.0
MKS_STANDOFF_HOLE = 2.6
MKS_HOLES = [
    (MKS_X_CENTER - 50.9, MKS_Y_CENTER - 37.9), # (+6.1, -48.9)
    (MKS_X_CENTER + 50.9, MKS_Y_CENTER - 37.9), # (+107.9, -48.9)
    (MKS_X_CENTER - 50.9, MKS_Y_CENTER + 37.9), # (+6.1, +26.9)
    (MKS_X_CENTER + 50.9, MKS_Y_CENTER + 37.9), # (+107.9, +26.9)
]

# Front Openings (Front Wall is at Y = -59.0 mm)
USB_CENTER_X = MKS_X_CENTER - 27.0  # +30.0 mm
USB_CENTER_Z = 62.0
USB_WIDTH    = 18.0
USB_HEIGHT   = 14.0
USB_RADIUS   = 2.0

AC_CENTER_X  = -65.0
AC_CENTER_Z  = 74.0
AC_WIDTH     = 27.5
AC_HEIGHT    = 47.5
AC_RADIUS    = 1.5
AC_HOLE_PITCH_X = 39.5
AC_HOLE_DIA     = 3.5

# Rear Opening (Rear Wall is at Y = +59.0 mm)
REAR_SLOT_CENTER_X = MKS_X_CENTER  # +57.0 mm
REAR_SLOT_CENTER_Z = 74.0
REAR_SLOT_LENGTH   = 70.0
REAR_SLOT_HEIGHT   = 18.0
REAR_SLOT_RADIUS   = 9.0

# Divider Cable Openings
OPENING_A_X = -65.0
OPENING_A_Y = -30.0
OPENING_A_W = 32.0
OPENING_A_D = 30.0

OPENING_B_X = -22.5
OPENING_B_Y = -10.0
OPENING_B_W = 35.0
OPENING_B_D = 40.0


# ==============================================================================
# PART 1: MAIN ENCLOSURE FRAME
# ==============================================================================

def build_main_enclosure_frame() -> bd.Solid:
    print("Building Main Enclosure Frame (without cylindrical lid posts)...")
    
    with bd.BuildPart() as frame:
        # 1. Outer Solid Body (Z: 0 to 99 mm)
        with bd.BuildSketch(bd.Plane.XY) as sk_out:
            bd.RectangleRounded(EXTERNAL_WIDTH, EXTERNAL_DEPTH, CORNER_RADIUS)
        bd.extrude(amount=FRAME_HEIGHT)
        
        # 2. Hollow out Lower Compartment (Z: -1 to 45 mm)
        with bd.BuildSketch(bd.Plane.XY.offset(-1.0)) as sk_low:
            bd.Rectangle(INTERNAL_WIDTH, INTERNAL_DEPTH)
        bd.extrude(amount=LOWER_HEIGHT + 1.0, mode=bd.Mode.SUBTRACT)
        
        # 3. Hollow out Upper Compartment (Z: 49 to 100 mm)
        with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_TOP)) as sk_up:
            bd.Rectangle(INTERNAL_WIDTH, INTERNAL_DEPTH)
        bd.extrude(amount=UPPER_HEIGHT + 1.0, mode=bd.Mode.SUBTRACT)

        # 4. DOWNWARD EAR REBATES, COAXIAL HOLES & CAPTURED NUT POCKETS
        # Applied to both Left Wall (X = -122) and Right Wall (X = +122)
        for sign in [-1, 1]:
            x_outer = sign * (EXTERNAL_WIDTH / 2.0)
            inward = -sign  # direction pointing into enclosure
            plane_outer = bd.Plane.YZ.offset(x_outer)
            x_rebate_inner = sign * (EXTERNAL_WIDTH / 2.0 - EAR_THICKNESS)
            x_boss_inner = sign * (EXTERNAL_WIDTH / 2.0 - EAR_THICKNESS - NUT_BOSS_EXT)

            for y in EAR_Y_LOCATIONS:
                # --- A. UPPER FASTENING POINTS (for TOP LID) ---
                # Outer rebate pocket for Top Lid ear (clean U-pocket cutting through top rim Z=99)
                with bd.BuildSketch(plane_outer):
                    with bd.Locations([(y, 93.875)]):
                        r_top = bd.Rectangle(EAR_WIDTH + 0.5, 22.25)
                        bot_v = [v for v in r_top.vertices() if v.Y < -8.0]
                        bd.fillet(bot_v, radius=EAR_CORNER_RAD)
                bd.extrude(amount=inward * EAR_THICKNESS, mode=bd.Mode.SUBTRACT)

                # Local reinforcement boss inside the frame
                with bd.BuildSketch(bd.Plane.YZ.offset(x_rebate_inner)):
                    with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                        bd.RectangleRounded(NUT_BOSS_WIDTH, NUT_BOSS_HEIGHT, 2.0)
                bd.extrude(amount=inward * NUT_BOSS_EXT, mode=bd.Mode.ADD)

                # Coaxial horizontal through-hole Ø3.3 mm (+0.3 mm clearance)
                with bd.BuildSketch(bd.Plane.YZ.offset(x_rebate_inner)):
                    with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                        bd.Circle(radius=EAR_HOLE_DIA / 2.0)
                bd.extrude(amount=inward * (NUT_BOSS_EXT + 2.0), mode=bd.Mode.SUBTRACT)

                # Hexagonal captured M3 nut pocket (open to inside)
                with bd.BuildSketch(bd.Plane.YZ.offset(x_boss_inner)):
                    with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                        bd.RegularPolygon(radius=NUT_RADIUS_OUT, side_count=6)
                bd.extrude(amount=-inward * NUT_DEPTH, mode=bd.Mode.SUBTRACT)

                # --- B. LOWER FASTENING POINTS (for BOTTOM LID) ---
                # Outer rebate pocket for Bottom Lid ear (clean U-pocket cutting through bottom rim Z=0)
                with bd.BuildSketch(plane_outer):
                    with bd.Locations([(y, 5.625)]):
                        r_bot = bd.Rectangle(EAR_WIDTH + 0.5, 21.25)
                        top_v = [v for v in r_bot.vertices() if v.Y > 8.0]
                        bd.fillet(top_v, radius=EAR_CORNER_RAD)
                bd.extrude(amount=inward * EAR_THICKNESS, mode=bd.Mode.SUBTRACT)

                # Local reinforcement boss inside the frame
                with bd.BuildSketch(bd.Plane.YZ.offset(x_rebate_inner)):
                    with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                        bd.RectangleRounded(NUT_BOSS_WIDTH, NUT_BOSS_HEIGHT, 2.0)
                bd.extrude(amount=inward * NUT_BOSS_EXT, mode=bd.Mode.ADD)

                # Coaxial horizontal through-hole Ø3.3 mm (+0.3 mm clearance)
                with bd.BuildSketch(bd.Plane.YZ.offset(x_rebate_inner)):
                    with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                        bd.Circle(radius=EAR_HOLE_DIA / 2.0)
                bd.extrude(amount=inward * (NUT_BOSS_EXT + 2.0), mode=bd.Mode.SUBTRACT)

                # Hexagonal captured M3 nut pocket (open to inside)
                with bd.BuildSketch(bd.Plane.YZ.offset(x_boss_inner)):
                    with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                        bd.RegularPolygon(radius=NUT_RADIUS_OUT, side_count=6)
                bd.extrude(amount=-inward * NUT_DEPTH, mode=bd.Mode.SUBTRACT)

        # 5. Divider Cable Openings (Z: 44 to 50 mm)
        # Opening A (AC Power Routing)
        with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_BOT - 1.0)):
            with bd.Locations([(OPENING_A_X, OPENING_A_Y)]):
                bd.RectangleRounded(OPENING_A_W, OPENING_A_D, 5.0)
        bd.extrude(amount=DIVIDER_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)
        
        # Opening B (DC & Control Routing)
        with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_BOT - 1.0)):
            with bd.Locations([(OPENING_B_X, OPENING_B_Y)]):
                bd.RectangleRounded(OPENING_B_W, OPENING_B_D, 5.0)
        bd.extrude(amount=DIVIDER_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)
        
        # 6. MKS Gen L Mounting: Recessed Hexagonal Captured M3 Nut Pockets (Zero Cylindrical Posts)
        for hx, hy in MKS_HOLES:
            # Coaxial clearance through-hole Ø3.3 mm (+0.3 mm clearance) through divider
            with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_BOT - 1.0)):
                with bd.Locations([(hx, hy)]):
                    bd.Circle(radius=EAR_HOLE_DIA / 2.0)
            bd.extrude(amount=DIVIDER_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)

            # Recessed hexagonal captured M3 nut pocket in divider top floor
            with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_TOP)):
                with bd.Locations([(hx, hy)]):
                    bd.RegularPolygon(radius=NUT_RADIUS_OUT, side_count=6)
            bd.extrude(amount=-NUT_DEPTH, mode=bd.Mode.SUBTRACT)

        # 7. S-120-24 Mounting: Flush Counterbored Holes (Zero Cylindrical Bosses)
        psu_holes = [
            (PSU_X_HOLE1, PSU_Y_HOLE1),
            (PSU_X_HOLE2, PSU_Y_HOLE1),
            (PSU_X_HOLE1, PSU_Y_HOLE2),
            (PSU_X_HOLE2, PSU_Y_HOLE2),
        ]
        for px, py in psu_holes:
            # Coaxial clearance through-hole Ø3.3 mm (+0.3 mm clearance) through divider
            with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_BOT - 1.0)):
                with bd.Locations([(px, py)]):
                    bd.Circle(radius=EAR_HOLE_DIA / 2.0)
            bd.extrude(amount=DIVIDER_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)

            # Recessed circular counterbore in divider top (screw head flush with floor)
            with bd.BuildSketch(bd.Plane.XY.offset(Z_DIVIDER_TOP)):
                with bd.Locations([(px, py)]):
                    bd.Circle(radius=EAR_CB_DIA / 2.0)
            bd.extrude(amount=-EAR_CB_DEPTH, mode=bd.Mode.SUBTRACT)

        # 8. Front Wall Features (Y = -59.0 mm -> Plane.XZ.offset(59.0))
        front_plane = bd.Plane.XZ.offset(EXTERNAL_DEPTH / 2.0)
        
        # AC-01A Cutout & Screw Holes
        with bd.BuildSketch(front_plane):
            with bd.Locations([(AC_CENTER_X, AC_CENTER_Z)]):
                bd.RectangleRounded(AC_WIDTH, AC_HEIGHT, AC_RADIUS)
                with bd.Locations([(-AC_HOLE_PITCH_X / 2.0, 0), (+AC_HOLE_PITCH_X / 2.0, 0)]):
                    bd.Circle(radius=AC_HOLE_DIA / 2.0)
        bd.extrude(amount=-(WALL_THICKNESS + 2.0), mode=bd.Mode.SUBTRACT)

        # USB Cutout
        with bd.BuildSketch(front_plane):
            with bd.Locations([(USB_CENTER_X, USB_CENTER_Z)]):
                bd.RectangleRounded(USB_WIDTH, USB_HEIGHT, USB_RADIUS)
        bd.extrude(amount=-(WALL_THICKNESS + 2.0), mode=bd.Mode.SUBTRACT)

        # 9. Rear Wall Feature: Large Capsule Slot (Y = +59.0 mm -> Plane.XZ.offset(-59.0))
        rear_plane = bd.Plane.XZ.offset(-EXTERNAL_DEPTH / 2.0)
        with bd.BuildSketch(rear_plane):
            with bd.Locations([(REAR_SLOT_CENTER_X, REAR_SLOT_CENTER_Z)]):
                bd.SlotOverall(width=REAR_SLOT_LENGTH, height=REAR_SLOT_HEIGHT)
        bd.extrude(amount=WALL_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)

        # 10. Thermal Ventilation Slots (Lower Compartment)
        # Right wall (X = +122.0 mm)
        right_plane = bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)
        with bd.BuildSketch(right_plane):
            for i in range(4):
                slot_z = 12.0 + i * 7.0
                with bd.Locations([(0.0, slot_z)]):
                    bd.SlotOverall(width=45.0, height=3.5)
        bd.extrude(amount=-(WALL_THICKNESS + 2.0), mode=bd.Mode.SUBTRACT)

        # Left wall (X = -122.0 mm)
        left_plane = bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)
        with bd.BuildSketch(left_plane):
            for i in range(4):
                slot_z = 12.0 + i * 7.0
                with bd.Locations([(15.0, slot_z)]):
                    bd.SlotOverall(width=35.0, height=3.5)
        bd.extrude(amount=WALL_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)

    body = frame.part
    body.label = "MAIN_ENCLOSURE_FRAME"
    return body


# ==============================================================================
# PART 2: TOP LID
# ==============================================================================

def build_top_lid() -> bd.Solid:
    print("Building Top Lid (with integral downward mounting ears as single body)...")
    with bd.BuildPart() as lid:
        # 1. Main flat plate (Z: 99 to 103 mm)
        with bd.BuildSketch(bd.Plane.XY.offset(Z_TOP)) as s:
            bd.RectangleRounded(EXTERNAL_WIDTH, EXTERNAL_DEPTH, CORNER_RADIUS)
        bd.extrude(amount=LID_THICKNESS)
        
        # 2. Alignment lip on underside (Z: 97.5 to 99 mm)
        with bd.BuildSketch(bd.Plane.XY.offset(Z_TOP - 1.5)) as s_lip:
            bd.Rectangle(INTERNAL_WIDTH - 0.5, INTERNAL_DEPTH - 0.5)
        bd.extrude(amount=1.5, mode=bd.Mode.ADD)

        # 3. Integral Downward Mounting Ears (Left & Right walls near 4 corners)
        # Extending from Z = 103.0 (top surface of lid) down to Z = 83.0 mm,
        # perfectly merging with the lid plate into a single continuous solid body.
        # Left ears (X = -122.0 mm)
        for y in EAR_Y_LOCATIONS:
            with bd.BuildSketch(bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, 93.0)]):
                    r = bd.Rectangle(EAR_WIDTH, 20.0)
                    bot_v = [v for v in r.vertices() if v.Y < -7.0]
                    bd.fillet(bot_v, radius=EAR_CORNER_RAD)
            bd.extrude(amount=EAR_THICKNESS, mode=bd.Mode.ADD) # into rebate (+X)
            
            # Recessed counterbore on outer face (depth 2.0 mm)
            with bd.BuildSketch(bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_CB_DIA / 2.0)
            bd.extrude(amount=EAR_CB_DEPTH, mode=bd.Mode.SUBTRACT)
            
            # Coaxial clearance through-hole Ø3.3 mm (+0.3 mm clearance)
            with bd.BuildSketch(bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_HOLE_DIA / 2.0)
            bd.extrude(amount=EAR_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)

        # Right ears (X = +122.0 mm)
        for y in EAR_Y_LOCATIONS:
            with bd.BuildSketch(bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, 93.0)]):
                    r = bd.Rectangle(EAR_WIDTH, 20.0)
                    bot_v = [v for v in r.vertices() if v.Y < -7.0]
                    bd.fillet(bot_v, radius=EAR_CORNER_RAD)
            bd.extrude(amount=-EAR_THICKNESS, mode=bd.Mode.ADD) # into rebate (-X)
            
            # Recessed counterbore on outer face
            with bd.BuildSketch(bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_CB_DIA / 2.0)
            bd.extrude(amount=-EAR_CB_DEPTH, mode=bd.Mode.SUBTRACT)
            
            # Coaxial clearance through-hole Ø3.3 mm (+0.3 mm clearance)
            with bd.BuildSketch(bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, TOP_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_HOLE_DIA / 2.0)
            bd.extrude(amount=-(EAR_THICKNESS + 2.0), mode=bd.Mode.SUBTRACT)

    body = lid.part
    body.label = "TOP_LID"
    return body


# ==============================================================================
# PART 3: BOTTOM LID
# ==============================================================================

def build_bottom_lid() -> bd.Solid:
    print("Building Bottom Lid (with integral mounting ears as single body)...")
    with bd.BuildPart() as lid:
        # 1. Main flat plate (Z: -4 to 0 mm)
        with bd.BuildSketch(bd.Plane.XY.offset(-LID_THICKNESS)) as s:
            bd.RectangleRounded(EXTERNAL_WIDTH, EXTERNAL_DEPTH, CORNER_RADIUS)
        bd.extrude(amount=LID_THICKNESS)
        
        # 2. Alignment lip on top face (Z: 0 to 1.5 mm)
        with bd.BuildSketch(bd.Plane.XY.offset(0.0)) as s_lip:
            bd.Rectangle(INTERNAL_WIDTH - 0.5, INTERNAL_DEPTH - 0.5)
        bd.extrude(amount=1.5, mode=bd.Mode.ADD)

        # 3. Convective Ventilation Slots below S-120-24
        with bd.BuildSketch(bd.Plane.XY.offset(-LID_THICKNESS - 1.0)):
            for i in range(8):
                sx = -55.0 + i * 18.0
                with bd.Locations([(sx, 0.0)]):
                    bd.SlotOverall(width=50.0, height=3.5, rotation=90)
        bd.extrude(amount=LID_THICKNESS + 3.0, mode=bd.Mode.SUBTRACT)

        # 4. Integral Mounting Ears extending toward main frame (Z: -4 to 16 mm),
        # perfectly merging with the bottom lid plate into a single continuous solid body.
        # Left ears (X = -122.0 mm)
        for y in EAR_Y_LOCATIONS:
            with bd.BuildSketch(bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, 6.0)]):
                    r = bd.Rectangle(EAR_WIDTH, 20.0)
                    top_v = [v for v in r.vertices() if v.Y > 7.0]
                    bd.fillet(top_v, radius=EAR_CORNER_RAD)
            bd.extrude(amount=EAR_THICKNESS, mode=bd.Mode.ADD)
            
            with bd.BuildSketch(bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_CB_DIA / 2.0)
            bd.extrude(amount=EAR_CB_DEPTH, mode=bd.Mode.SUBTRACT)
            
            with bd.BuildSketch(bd.Plane.YZ.offset(-EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_HOLE_DIA / 2.0)
            bd.extrude(amount=EAR_THICKNESS + 2.0, mode=bd.Mode.SUBTRACT)

        # Right ears (X = +122.0 mm)
        for y in EAR_Y_LOCATIONS:
            with bd.BuildSketch(bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, 6.0)]):
                    r = bd.Rectangle(EAR_WIDTH, 20.0)
                    top_v = [v for v in r.vertices() if v.Y > 7.0]
                    bd.fillet(top_v, radius=EAR_CORNER_RAD)
            bd.extrude(amount=-EAR_THICKNESS, mode=bd.Mode.ADD)
            
            with bd.BuildSketch(bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_CB_DIA / 2.0)
            bd.extrude(amount=-EAR_CB_DEPTH, mode=bd.Mode.SUBTRACT)
            
            with bd.BuildSketch(bd.Plane.YZ.offset(EXTERNAL_WIDTH / 2.0)):
                with bd.Locations([(y, BOT_EAR_HOLE_Z)]):
                    bd.Circle(radius=EAR_HOLE_DIA / 2.0)
            bd.extrude(amount=-(EAR_THICKNESS + 2.0), mode=bd.Mode.SUBTRACT)

    body = lid.part
    body.label = "BOTTOM_LID"
    return body


# ==============================================================================
# MAIN EXPORT ENTRYPOINT
# ==============================================================================

if __name__ == "__main__":
    out_dir = Path(__file__).parent
    
    # 1. Main Enclosure Frame
    frame = build_main_enclosure_frame()
    frame_path = out_dir / "MAIN_ENCLOSURE_FRAME.step"
    bd.export_step(frame, str(frame_path))
    print(f"Exported: {frame_path} (Volume: {frame.volume:.1f} mm³)")

    # 2. Top Lid
    top = build_top_lid()
    top_path = out_dir / "TOP_LID.step"
    bd.export_step(top, str(top_path))
    print(f"Exported: {top_path} (Volume: {top.volume:.1f} mm³)")

    # 3. Bottom Lid
    bot = build_bottom_lid()
    bot_path = out_dir / "BOTTOM_LID.step"
    bd.export_step(bot, str(bot_path))
    print(f"Exported: {bot_path} (Volume: {bot.volume:.1f} mm³)")

    print("\nAll 3 enclosure STEP parts generated successfully with downward mounting ears!")
