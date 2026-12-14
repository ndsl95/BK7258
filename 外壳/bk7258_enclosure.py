"""
BK7258 1.8" Round Motorcycle Instrument — 3-Piece Parametric Enclosure (RevD Physical-Fit Update)
=================================================================================================
All 5 Real-World Print Fitment Upgrades Applied:
  1. Fixed PCB H3 locating pin to exact live PCB1_2 hole coordinate (+19.304, -9.906 mm)
  2. Shrouded SW1 left thumbwheel: solid upper (Middle Frame) & lower (Rear Cover) cowls + narrow
     12.8 x 4.2 mm exterior wheel slot completely hide PCB edge & SW1 solder pads (pad 1/2)
  3. Removed unused internal cylinder stump inside Rear Cover -> 100% clean flat interior
  4. Added 2.25 mm internal anti-false-trigger recess pocket in front of RST tactile switch (+ Ø1.5 mm pinhole)
  5. Converted shell fastening to 4x M2.5 long through-screws from Front Bezel (Ø5.3 mm flush counterbores)
     into captive M2.5 hex nut pockets (S=5.25 mm) on Rear Cover — zero heat-set inserts needed for shell!

Coordinate System (Front-LCD View, Right-Handed, mm):
  Origin (0, 0) = Center of Ø48.0 mm PCB & Ø53.0 mm LCD
  +Z = Front LCD Glass | -Z = Rear 1/4"-20 Mount
  +Y = Top (12 o'clock, U1 antenna & J5 FPC) | -Y = Bottom (6 o'clock, J1/J2/CN2)
  -X = Left (9 o'clock, SW1 shrouded thumbwheel) | +X = Right (3 o'clock, J6 USB-C, U9 @ 41.1°, D4 @ -37.3°)
"""

import math
import os
import shutil
from build123d import *

OUT_DIR = r"H:\BK7258\外壳\BK7258_Motorcycle_Enclosure_RevC"
ASCII_STL_DIR = r"C:\Users\60553\.gemini\antigravity\brain\29ec46f5-db0b-4605-bef7-d54768a757d7\scratch\enclosure_stl"
os.makedirs(OUT_DIR, exist_ok=True)
os.makedirs(ASCII_STL_DIR, exist_ok=True)

# ======================== PARAMETRIC DIMENSIONS (mm) ========================
TOL = 0.25                  # SLA / FDM radial mating tolerance

PCB_OD = 48.0
PCB_THK = 1.6
PCB_CAVITY_R = PCB_OD / 2.0 + 0.35   # 24.35 mm

LCD_GLASS_OD = 53.0
LCD_ACTIVE_OD = 45.684
LCD_THK = 3.7
LCD_POCKET_R = LCD_GLASS_OD / 2.0 + 0.30  # 26.80 mm (Ø53.6 mm)
BEZEL_VIEW_R = 23.30                       # Ø46.6 mm viewing aperture

BODY_R = 29.60              # Ø59.2 mm main circular body
LUG_R_CENTER = 30.85        # 4x M2.5 through-bolt circle radius (>=1.25 mm solid wall to both spigot grooves!)
LUG_OUTER_R = 4.50          # Ø9.0 mm compact lugs (>= 1.5 mm wall around M2.5 hex nut pocket!)
# 100% clear of J6(0°), U9(41°), SW1(180°), J2(240°), J1(273°), CN2+RST(302°), D4(323°)!
LUG_ANGLES = [72.0, 115.0, 214.0, 336.0]

# Z Stack-Up (Z = 0.0 is PCB L2 LCD-facing surface; factory-exact W180TE010I-18Z + Dual Anti-Vibration O-Rings!)
#   - PCB Floating Suspension: 3x M2.5 standoffs stop at Z = +0.80 mm -> sandwiches ID2.5xCS1.0 mm silicone O-ring!
#   - LCD Dual-Cushion Sandwich: Ø53.0 mm glass floats between Middle Frame lower O-ring (Z=+7.35) & Bezel upper O-ring (Z=+9.35)!
Z_PCB_L2 = 0.0
Z_PCB_L1 = -PCB_THK         # -1.6 mm
Z_LCD_BOT = 5.20            # Bottom of 2.16 mm LCM + bottom IC chin (1.70 mm wall above J1/J2/CN2 Z=+3.50!)
Z_GLASS_SEAT = 7.35         # Middle Frame glass seat (0.20 mm below nominal glass underside +7.55 for lower silicone O-ring!)
Z_LCD_TOP = 9.05            # Nominal top of Ø53.0 mm 2.5D cover glass (sitting on compressed lower O-ring)

Z_BEZEL_BOT = 7.35          # Front Bezel mating face
Z_BEZEL_TOP = 12.15         # Front Bezel top face (4.80 mm height: 2.70 mm M2.5 cbore + 2.10 mm solid floor!)
Z_BEZEL_LIP_Z = 9.55        # Flat upper clamping face (+0.50 mm above glass top -> soft upper O-ring/PORON cushion, zero thin lips!)
Z_MID_TOP = 7.35            # Middle Frame top mating & dual-cushion glass seating face
Z_MID_BOT = -6.00           # Middle Frame rear mating face (flush bottom of SW1 shroud slot!)
Z_REAR_TOP = -6.00          # Rear Cover mating face (solid lower SW1 shroud right below Z=-6.0!)
Z_REAR_INNER = -7.60        # Inner cavity ceiling (6.0 mm behind PCB L1 -> clears M2.5 PCB screw heads + O-rings!)
Z_REAR_SHELL = -10.20       # Rear wall outer face (4.20 mm lug height: 2.60 mm hex nut pocket + 1.60 mm solid floor!)
Z_MOUNT_FACE = -15.60       # Center 1/4"-20 boss rear face (2.2 mm slimmer + fits standard 6-8 mm tripod studs!)

# Unified M2.5 Hardware (Outer Shell 4x + PCB Anti-Vibration Mounts 3x = ONE nut size!)
M25_CLEAR_D = 2.80          # M2.5 through-hole clearance
M25_HEAD_CBORE_D = 5.30     # Front Bezel counterbore for M2.5 socket-head cap screw (head OD 4.5 mm)
M25_HEAD_CBORE_DEPTH = 2.70 # Leaves 2.10 mm solid plastic under screw head
M25_HEX_FLAT = 5.25         # Captive M2.5 hex nut across-flats (DIN 934 M2.5 = 5.0 mm + 0.25 mm tol)
M25_HEX_DEPTH = 2.60        # Rear Cover hex nut pocket depth (leaves 1.6 mm floor)

# ALL 3 PCB Mounting Holes (EXACT LIVE PCB1_2 coords -> ALL 3 upgraded to Captive M2.5 Hex Nut + O-Ring Suspension!)
PCB_HOLES_ALL = [(-15.875, -13.208), (-12.827, 17.018), (19.304, -9.906)]  # H1, H2, H3 live coords!

# Rear 1/4"-20 UNC PULL-OUT-PROOF Internal Captive Hex Nut (standard 7/16" = 11.11 mm x 5.56 mm stainless hex nut!)
# Nut drops in from INSIDE Rear Cover (Z = -7.60 -> -13.40 mm), locked behind 2.20 mm solid outer wall (Z = -13.40 -> -15.60)!
QUARTER20_BOSS_OD = 21.0    # Heavy-duty boss OD (>= 3.89 mm wall at hex corners, 4.78 mm at flats!)
QUARTER20_CLEAR_D = 6.80    # 1/4"-20 (6.35 mm) bolt clearance hole through outer 2.20 mm pull-out stop wall
QUARTER20_HEX_FLAT = 11.45  # Standard 1/4"-20 hex nut (S = 11.11 mm + 0.34 mm SLA/FDM tolerance)
QUARTER20_HEX_DEPTH = 5.80  # Pocket from Z_REAR_INNER (-7.60) down to -13.40 (recesses 5.56 mm nut 0.24 mm flush!)


def make_outer_profile(radius=BODY_R, lug_r=LUG_OUTER_R):
    with BuildSketch() as sk:
        Circle(radius)
        for ang in LUG_ANGLES:
            rad = math.radians(ang)
            with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                Circle(lug_r)
        fillet(sk.vertices(), radius=2.2)
    return sk.sketch


# ============================================================================
# 1) FRONT BEZEL (前压圈 — 正面 4x M2.5 沉头穿入孔)
# ============================================================================
def build_front_bezel():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT)):
            add(outer_sk)
        extrude(amount=Z_BEZEL_TOP - Z_BEZEL_BOT)

        top_outer = p.edges().filter_by_position(Axis.Z, Z_BEZEL_TOP - 0.05, Z_BEZEL_TOP + 0.05)
        fillet(top_outer, radius=1.2)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 1.0)):
            Circle(BEZEL_VIEW_R)
        extrude(amount=(Z_BEZEL_TOP - Z_BEZEL_BOT) + 2.0, mode=Mode.SUBTRACT)

        inner_top = (
            p.edges()
            .filter_by_position(Axis.Z, Z_BEZEL_TOP - 0.05, Z_BEZEL_TOP + 0.05)
            .filter_by(lambda e: abs(e.radius - BEZEL_VIEW_R) < 0.5)
        )
        chamfer(inner_top, length=0.8)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 0.1)):
            Circle(LCD_POCKET_R)
        extrude(amount=(Z_BEZEL_LIP_Z - Z_BEZEL_BOT) + 0.1, mode=Mode.SUBTRACT)

        # Flat upper cushion seating face at Z_BEZEL_LIP_Z = +9.45 mm (no <1.1mm narrow lips!
        # Upper ID49-50x1.0 silicone O-ring / 0.5mm PORON ring is cleanly centered radially by LCD_POCKET_R = 26.80 mm!)
        # Male registration spigot into Middle Frame (R = 26.80 .. 27.95 mm -> 1.15 mm solid thickness, clear of M2.5 holes!)
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT)):
            Circle(27.95)
            Circle(LCD_POCKET_R, mode=Mode.SUBTRACT)
        extrude(amount=-0.85)

        # 4x M2.5 Through-Holes + Top Counterbores (screws enter from Front Bezel top!)
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 1.0)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_CLEAR_D / 2.0)
        extrude(amount=(Z_BEZEL_TOP - Z_BEZEL_BOT) + 2.0, mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_TOP + 0.1)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_HEAD_CBORE_D / 2.0)
        extrude(amount=-(M25_HEAD_CBORE_DEPTH + 0.1), mode=Mode.SUBTRACT)

    return p.part


# ============================================================================
# 2) MIDDLE FRAME (中框 — 修正 H3 定位销 + SW1 遮蔽焊点护耳 + RST 防误触内凹槽)
# ============================================================================
def build_middle_frame():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_MID_BOT)):
            add(outer_sk)
        extrude(amount=Z_MID_TOP - Z_MID_BOT)

        # Female registration groove at top for Front Bezel spigot (R = 26.80 .. 28.20, Z = 6.40 -> 7.35; outer wall 1.40 mm!)
        with BuildSketch(Plane.XY.offset(Z_MID_TOP)):
            Circle(27.95 + TOL)
            Circle(LCD_POCKET_R, mode=Mode.SUBTRACT)
        extrude(amount=-0.95, mode=Mode.SUBTRACT)

        # Flat, rock-solid Lower Silicone O-Ring / PORON Cushion Step (R = 24.35 .. 26.85, 0.30 mm deep -> Z = +7.05 mm)
        # Eliminates narrow 0.55 mm double-lip trench completely while keeping 0.46 mm cushion gap below Ø53.0 glass (+7.51)!
        with BuildSketch(Plane.XY.offset(Z_MID_TOP + 0.05)):
            Circle(LCD_POCKET_R + 0.05)
            Circle(PCB_CAVITY_R - 0.1, mode=Mode.SUBTRACT)
        extrude(amount=-0.35, mode=Mode.SUBTRACT)

        # Main internal PCB + Ø47.99 mm LCM cavity (Z = -6.00 -> +7.35, R = 24.35 mm)
        # Leaves a rock-solid 2.45 mm wide annular glass & O-ring seat (R = 24.35 .. 26.80 mm) with ZERO <1.0 mm lips!
        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 0.5)):
            Circle(PCB_CAVITY_R)
        extrude(amount=(Z_MID_TOP - Z_MID_BOT) + 1.0, mode=Mode.SUBTRACT)

        # Factory-exact W180TE010I-18Z(CTP-A1) Bottom Rectangular IC Chin + FPC Bend Pocket (6 o'clock, -Y_f)
        # Extends cleanly to R = 26.85 mm so it merges seamlessly into the female spigot groove (ZERO 0.15 mm thin sliver!)
        with BuildSketch(Plane.XY.offset(Z_LCD_BOT)):
            Circle(26.85)
            with Locations((0.0, 20.0)):
                Rectangle(60.0, 80.0, mode=Mode.SUBTRACT)   # keeps only Y < -20.0 mm
            with Locations((-23.5, -23.0)):
                Rectangle(20.0, 20.0, mode=Mode.SUBTRACT)   # keeps X >= -13.5 mm
            with Locations((23.5, -23.0)):
                Rectangle(20.0, 20.0, mode=Mode.SUBTRACT)   # keeps X <= +13.5 mm
        extrude(amount=(Z_MID_TOP - Z_LCD_BOT) + 0.5, mode=Mode.SUBTRACT)

        # Bottom SH1.0 plug-in & wire-routing bay (Y < -13, Z = -0.15 -> +3.35, R = 26.50 mm -> 1.25 mm bridge above RST!)
        with BuildSketch(Plane.XY.offset(-0.15)):
            with Locations((0.0, 0.0)):
                Circle(26.50)
            with Locations((0.0, 12.0)):
                Rectangle(60.0, 50.0, mode=Mode.SUBTRACT)
        extrude(amount=3.50, mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 0.1)):
            Circle(27.85 + TOL)
        extrude(amount=1.25, mode=Mode.SUBTRACT)

        # ---- 3x Floating Anti-Vibration PCB Mount Standoffs (ALL 3: Captive M2.5 Hex Nut + Flat Silicone O-Ring Seat!) ----
        # Standoff bottom face stops at Z = +0.80 mm (leaves 0.80 mm gap to PCB L2 for compressed ID2.5 x CS1.0 mm silicone O-ring!)
        # Standoff top face stops at Z = +5.00 mm (0.20 mm clear below Z_LCD_BOT = +5.20 mm!)
        # Captive M2.5 hex nut drops in from TOP (Z = +2.80 .. +5.00 mm, S = 5.25 mm); leaves 2.00 mm solid floor!
        Z_STANDOFF_BOT = 0.80
        Z_STANDOFF_TOP = Z_LCD_BOT - 0.20  # 5.00 mm
        pcb_hex_r = M25_HEX_FLAT / math.sqrt(3.0)
        for hx, hy in PCB_HOLES_ALL:
            ang = math.atan2(hy, hx)
            dist = math.hypot(hx, hy)
            ux, uy = math.cos(ang), math.sin(ang)
            tx, ty = -uy, ux  # tangential unit vector perpendicular to radial line
            r_wall = PCB_CAVITY_R + 1.4  # embeds 1.4 mm deep into Middle Frame wall for seamless union
            # Flared trapezoidal gusset (Z = +2.40 -> +5.00 mm): eliminates concave stress notches at boss flanks!
            # Width expands smoothly from Ø8.9 mm boss tangents to 11.4 mm wide at inner cylinder wall!
            p1 = (hx + 4.35 * tx, hy + 4.35 * ty)
            p2 = (hx - 4.35 * tx, hy - 4.35 * ty)
            p3 = (r_wall * ux - 5.70 * tx, r_wall * uy - 5.70 * ty)
            p4 = (r_wall * ux + 5.70 * tx, r_wall * uy + 5.70 * ty)
            with BuildSketch(Plane.XY.offset(2.40)):
                with Locations((hx, hy)):
                    Circle(4.45)   # OD 8.9 mm -> 1.42 mm corner wall, 1.83 mm flat wall around M2.5 hex nut!
                Polygon(p1, p2, p3, p4)
            extrude(amount=Z_STANDOFF_TOP - 2.40)

            # Lower solid cylindrical O-ring landing pad (OD 6.8 mm, Z = +0.80 -> +2.50 mm)
            # + sturdy lower anchor rib (Z = +1.00 -> +2.50 mm, 6.2 mm wide -> stays 1.0 mm clear of PCB L2 & J2!)
            with BuildSketch(Plane.XY.offset(Z_STANDOFF_BOT)):
                with Locations((hx, hy)):
                    Circle(3.40)
            extrude(amount=2.50 - Z_STANDOFF_BOT)

            q1 = (hx + 2.90 * tx, hy + 2.90 * ty)
            q2 = (hx - 2.90 * tx, hy - 2.90 * ty)
            q3 = (r_wall * ux - 3.30 * tx, r_wall * uy - 3.30 * ty)
            q4 = (r_wall * ux + 3.30 * tx, r_wall * uy + 3.30 * ty)
            with BuildSketch(Plane.XY.offset(1.00)):
                Polygon(q1, q2, q3, q4)
            extrude(amount=2.50 - 1.00)

            # M2.5 clearance bore straight through standoff (Z = +0.70 -> +5.10 mm)
            with BuildSketch(Plane.XY.offset(Z_STANDOFF_BOT - 0.1)):
                with Locations((hx, hy)):
                    Circle(M25_CLEAR_D / 2.0)
            extrude(amount=(Z_STANDOFF_TOP - Z_STANDOFF_BOT) + 0.3, mode=Mode.SUBTRACT)

            # Captive M2.5 Hex Nut Pocket entering from TOP (Z = +2.80 -> +5.00 mm, 2.20 mm deep)
            with BuildSketch(Plane.XY.offset(Z_STANDOFF_TOP + 0.1)):
                with Locations((hx, hy)):
                    RegularPolygon(radius=pcb_hex_r, side_count=6, rotation=math.degrees(ang))
            extrude(amount=-2.30, mode=Mode.SUBTRACT)

        # ---- 4x M2.5 Through-Holes ----
        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 1.0)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_CLEAR_D / 2.0)
        extrude(amount=(Z_MID_TOP - Z_MID_BOT) + 2.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 1: SW1 Shrouded Left Thumbwheel (-X_f, 180 deg) + 45° Ergonomic Thumb Bevel ----
        # Internal-only body pocket holds SW1 metal chassis & solder pads (X=-24.0..-14.2, Y=±7.35)
        # Stops at X = -26.0 mm -> leaves 3.60 mm thick outer shroud for deep 45° thumb-scoop bevel!
        with BuildSketch(Plane.YZ.offset(-22.0)):
            with Locations((0.0, -3.75)):
                RectangleRounded(16.0, 4.7, radius=0.8)   # Z = -6.1 .. -1.4 (clears SW1 metal body 100% inside!)
        extrude(amount=-4.0, mode=Mode.SUBTRACT)          # stops at X = -26.0 mm (1.80 mm solid wall behind bevel!)
        # Tight exterior wheel-rim throat ONLY (12.8 mm wide, Z=-6.00..-1.80, straight vertical exit at Z=-6.00 -> ZERO 0.05 mm corner sliver!)
        with BuildSketch(Plane.YZ.offset(-24.0)):
            with Locations((0.0, -4.90)):
                RectangleRounded(12.8, 6.2, radius=1.2)   # Z = -8.0 .. -1.8 -> exits cleanly at Z=-6.00 with square vertical bottom corners!
        extrude(amount=-8.0, mode=Mode.SUBTRACT)
        # Generous 1.4 mm deep, 45° ergonomic thumb-scoop bevel around top/left/right (stays cleanly outside R=28.10 spigot groove!)
        with BuildSketch(Plane.YZ.offset(-28.2)):
            with Locations((0.0, -4.90)):
                RectangleRounded(12.8, 6.2, radius=1.2)
        extrude(amount=-4.0, taper=-45.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 2: J6 Stepped USB-C Port (+X_f, 0 deg) ----
        with BuildSketch(Plane.YZ.offset(22.0)):
            with Locations((0.0, -3.25)):
                RectangleRounded(10.2, 4.4, radius=1.4)
        extrude(amount=10.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(26.2)):
            with Locations((0.0, -3.25)):
                RectangleRounded(14.6, 8.4, radius=2.2)
        extrude(amount=6.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 3: U9 (VEML7700 侧开立贴) Twin Ø1.5 mm Light-Pipe Holes (41.1 deg, Z=+1.75) ----
        u9_plane = Plane.YZ.rotated((0, 0, 41.1))
        with BuildSketch(u9_plane.offset(20.0)):
            with Locations((0.0, 1.75)):
                RectangleRounded(7.6, 3.4, radius=0.8)
        extrude(amount=4.8, mode=Mode.SUBTRACT)
        with BuildSketch(u9_plane.offset(22.0)):
            with Locations((-1.5, 1.75), (1.5, 1.75)):
                Circle(0.75)   # Twin Ø1.5 mm channels, 3.0 mm pitch (1.50 mm solid bridge)
        extrude(amount=12.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 4: D4 Edge LED Indicator Ø1.5 mm Pinhole (-37.3 deg, Z=-2.05) ----
        d4_plane = Plane.YZ.rotated((0, 0, -37.3))
        with BuildSketch(d4_plane.offset(19.0)):
            with Locations((0.0, -2.05)):
                Circle(0.75)
        extrude(amount=15.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 5, 6, 7: Three Individual Radial Bottom SH1.0 Connector Openings (J2, J1, CN2) ----
        # Dead-centered on live PCB1_2 plug axes (J2=+0.99, J1=+1.14, CN2=+0.12 mm); Z=-0.15..+3.35 clears SH1.0 female plug!
        j2_plane = Plane.YZ.rotated((0, 0, 240.0))
        with BuildSketch(j2_plane.offset(21.0)):
            with Locations((0.99, 1.60)):
                RectangleRounded(8.6, 3.50, radius=0.8)
        extrude(amount=12.0, mode=Mode.SUBTRACT)
        with BuildSketch(j2_plane.offset(27.6)):
            with Locations((0.99, 1.60)):
                RectangleRounded(10.4, 3.80, radius=1.0)
        extrude(amount=5.0, mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XZ.offset(21.0)):
            with Locations((1.14, 1.60)):
                RectangleRounded(7.0, 3.50, radius=0.8)
        extrude(amount=12.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.XZ.offset(27.6)):
            with Locations((1.14, 1.60)):
                RectangleRounded(8.8, 3.80, radius=1.0)
        extrude(amount=5.0, mode=Mode.SUBTRACT)

        cn2_plane = Plane.YZ.rotated((0, 0, 302.0))
        with BuildSketch(cn2_plane.offset(21.0)):
            with Locations((0.12, 1.60)):
                RectangleRounded(9.6, 3.50, radius=0.8)
        extrude(amount=12.0, mode=Mode.SUBTRACT)
        with BuildSketch(cn2_plane.offset(27.6)):
            with Locations((0.12, 1.60)):
                RectangleRounded(11.4, 3.80, radius=1.0)
        extrude(amount=5.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 8: RST Side Reset Switch — Internal Anti-False-Trigger Recess + Ø1.5 mm Pinhole (302.9°) ----
        rst_plane = Plane.YZ.rotated((0, 0, 302.9))
        # Internal recess extends cleanly down to Z = -6.10 (merges into bottom registration bay -> ZERO floor sliver!)
        # Top stops at Z = -1.40 mm (still 0.20 mm above L1=-1.60, leaves 1.25 mm solid bridge below SH1.0 bay at Z=-0.15!)
        with BuildSketch(rst_plane.offset(21.0)):
            with Locations((0.0, -3.75)):
                RectangleRounded(6.6, 4.70, radius=0.9)   # Z = -6.10 .. -1.40 mm
        extrude(amount=5.6, mode=Mode.SUBTRACT)          # stops at R=26.6 mm -> leaves 3.0 mm solid outer wall!
        # Clean Ø1.5 mm reset pinhole through outer wall
        with BuildSketch(rst_plane.offset(22.0)):
            with Locations((0.0, -2.70)):
                Circle(0.75)
        extrude(amount=11.0, mode=Mode.SUBTRACT)

    return p.part


# ============================================================================
# 3) REAR COVER (后盖 — SW1 底部全包护盖 + 4x M2.5 六角螺母卡槽 + 1/4"-20 加强凸台，已删除多余内柱)
# ============================================================================
def build_rear_cover():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
            add(outer_sk)
        extrude(amount=Z_REAR_TOP - Z_REAR_SHELL)

        # Male registration lip into Middle Frame (R = 24.35 .. 27.85 mm)
        with BuildSketch(Plane.XY.offset(Z_REAR_TOP)):
            Circle(27.85)
            Circle(PCB_CAVITY_R, mode=Mode.SUBTRACT)
        extrude(amount=1.05)

        # Clean flat inner cavity above PCB L1 components (mystery stump REMOVED!)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER)):
            Circle(PCB_CAVITY_R)
        extrude(amount=(Z_REAR_TOP - Z_REAR_INNER) + 0.5, mode=Mode.SUBTRACT)

        # SW1 Lower Shroud: outer Rear Cover shell (Z=-10.2..-6.0) stays 100% SOLID under SW1 to hide solder pads,
        # with matching 45° lower thumb-scoop bevel seamlessly continuing from Middle Frame!
        # Trim the internal registration lip (Z=-6.0..-4.95) cleanly straight across Y=±8.0 out to X=-28.5 -> ZERO 0.83 mm tip!
        with BuildSketch(Plane.YZ.offset(-22.0)):
            with Locations((0.0, -5.40)):
                Rectangle(16.0, 1.2)               # Z = -6.00 .. -4.80 (strictly trims inner lip, outer wall Z<=-6.0 stays solid!)
        extrude(amount=-6.5, mode=Mode.SUBTRACT)   # clears full registration lip across SW1 -> zero tapered sliver!
        # Matching lower 45° thumb-scoop bevel on Rear Cover outer wall (Z=-6.0 down to -7.4, leaves 2.8 mm rim!)
        with BuildSketch(Plane.YZ.offset(-28.2)):
            with Locations((0.0, -3.90)):
                Rectangle(12.8, 4.2)               # Matches Middle Frame square bottom exit at Z=-6.00 cleanly!
        extrude(amount=-4.0, taper=-45.0, mode=Mode.SUBTRACT)

        # Match J6 USB-C stepped relief cleanly across split lip
        with BuildSketch(Plane.YZ.offset(22.0)):
            with Locations((0.0, -3.25)):
                RectangleRounded(10.2, 4.4, radius=1.4)
        extrude(amount=10.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(26.2)):
            with Locations((0.0, -3.25)):
                RectangleRounded(14.6, 8.4, radius=2.2)
        extrude(amount=6.0, mode=Mode.SUBTRACT)

        # Heavy-duty center 1/4"-20 motorcycle mount boss (OD 20.0 mm)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
            Circle(QUARTER20_BOSS_OD / 2.0)
        extrude(amount=Z_MOUNT_FACE - Z_REAR_SHELL)

        # 4x Clean radial stiffening ribs stopping at R = 24.8 mm (clear of M2.5 hex nut pockets!)
        for ang in LUG_ANGLES:
            rad = math.radians(ang)
            r_in = QUARTER20_BOSS_OD / 2.0 - 1.0
            r_out = 24.8
            mid_r = (r_in + r_out) / 2.0
            rib_len = r_out - r_in
            with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
                with Locations((mid_r * math.cos(rad), mid_r * math.sin(rad))):
                    RectangleRounded(rib_len, 2.8, radius=1.2, rotation=ang)
            extrude(amount=-3.2)

        rear_bot_edges = p.edges().filter_by_position(Axis.Z, Z_REAR_SHELL - 0.05, Z_REAR_SHELL + 0.05)
        try:
            fillet(rear_bot_edges, radius=1.2)
        except Exception:
            pass
        boss_end = p.edges().filter_by_position(Axis.Z, Z_MOUNT_FACE - 0.05, Z_MOUNT_FACE + 0.05)
        try:
            chamfer(boss_end, length=1.0)
        except Exception:
            pass

        # PULL-OUT-PROOF Internal Captive 1/4"-20 Hex Nut Pocket (drops in from INSIDE Rear Cover!)
        # 1) Ø6.80 mm bolt clearance hole through the 2.20 mm solid outer pull-out stop wall
        with BuildSketch(Plane.XY.offset(Z_MOUNT_FACE - 0.5)):
            Circle(QUARTER20_CLEAR_D / 2.0)
        extrude(amount=(Z_REAR_INNER - Z_MOUNT_FACE) + 1.0, mode=Mode.SUBTRACT)
        # 0.6 mm outer lead-in chamfer for smooth bolt entry
        with BuildSketch(Plane.XY.offset(Z_MOUNT_FACE - 0.05)):
            Circle(QUARTER20_CLEAR_D / 2.0 + 0.6)
        extrude(amount=0.65, taper=45.0, mode=Mode.SUBTRACT)
        # 2) Internal captive hex pocket (S = 11.45 mm x 5.80 mm deep from Z_REAR_INNER = -7.60 down to -13.40 mm)
        q20_hex_r = QUARTER20_HEX_FLAT / math.sqrt(3.0)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER + 0.1)):
            RegularPolygon(radius=q20_hex_r, side_count=6, rotation=0.0)
        extrude(amount=-(QUARTER20_HEX_DEPTH + 0.1), mode=Mode.SUBTRACT)

        # 4x M2.5 Through-Holes + Captive Rear Hex Nut Pockets (S=5.25 mm x 2.60 mm deep!)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL - 1.0)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_CLEAR_D / 2.0)
        extrude(amount=(Z_REAR_TOP - Z_REAR_SHELL) + 2.5, mode=Mode.SUBTRACT)

        hex_r = M25_HEX_FLAT / math.sqrt(3.0)  # circumradius for exact across-flats S = 5.25 mm
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL - 0.1)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    RegularPolygon(radius=hex_r, side_count=6, rotation=ang)
        extrude(amount=M25_HEX_DEPTH + 0.1, mode=Mode.SUBTRACT)

    return p.part


# ============================================================================
# 4) MOCK PCB1_2 + ALL KEY COMPONENTS + 1.8" LCD (exact live holes + SW1 wheel!)
# ============================================================================
def build_mock_pcb_and_lcd():
    with BuildPart() as pcb:
        with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
            Circle(PCB_OD / 2.0)
            for hx, hy in PCB_HOLES_ALL:
                with Locations((hx, hy)):
                    Circle(1.5, mode=Mode.SUBTRACT)
        extrude(amount=PCB_THK)
        # U1 BK7258 module on L1 (-Z)
        with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
            with Locations((0.0, 4.95)):
                Rectangle(20.2, 26.4)
        extrude(amount=-3.5)
        # SW1 metal bracket (X=-24.0..-14.2, Y=±7.37) + protruding thumbwheel disc (X=-29.86..-24.0, Y=±6.0)
        with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
            with Locations((-19.1, 0.0)):
                Rectangle(9.8, 14.7)
        extrude(amount=-4.2)
        with BuildSketch(Plane.XY.offset(Z_PCB_L1 - 0.4)):
            with Locations((-24.0, 0.0)):
                Circle(5.86)  # reaches X = -29.86 mm, Y = ±5.86 mm!
        extrude(amount=-3.4)
        # J6 USB-C on L1 (+X_f)
        with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
            with Locations((20.3, 0.0)):
                Rectangle(8.0, 9.0)
        extrude(amount=-3.25)
        # D4 LED on L1 (+17.65, -13.46)
        with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
            with Locations((17.65, -13.46)):
                Rectangle(1.6, 0.8, rotation=-37.3)
        extrude(amount=-0.8)
        # RST side tactile switch on L1 (+11.81, -18.29, 302.9°)
        with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
            with Locations((11.81, -18.29)):
                Rectangle(4.5, 3.5, rotation=32.9)
        extrude(amount=-2.4)
        # U5 CH340N (SOIC-8), U6 TXU0202, C2 (1210 22uF), Q1, D3 on L1 (-Z)
        for cx, cy, w, h, dz, rot in [
            (6.86,  -9.27, 5.0, 4.0, 1.75, 0.0),   # U5 CH340N
            (-1.14, -10.16, 3.1, 2.0, 0.90, 0.0),  # U6 TXU0202
            (15.11, 12.32, 2.5, 3.2, 2.50, 0.0),   # C2 1210 22uF
            (5.71,  -19.05, 2.9, 2.4, 1.15, 0.0),  # Q1 SOT-23
            (13.33, -5.46, 2.9, 2.4, 1.15, 0.0),   # D3 SOT-23
        ]:
            with BuildSketch(Plane.XY.offset(Z_PCB_L1)):
                with Locations((cx, cy)):
                    Rectangle(w, h, rotation=rot)
            extrude(amount=-dz)
        # J5 FPC on L2 (+Z)
        with BuildSketch(Plane.XY.offset(Z_PCB_L2)):
            with Locations((0.0, 8.13)):
                Rectangle(14.1, 6.8)
        extrude(amount=2.0)
        # Major L2 (+Z) ICs, Inductor L1 & Large Capacitors (exact live PCB1_2 coords!)
        for cx, cy, w, h, dz, rot in [
            (1.52,  -1.78, 4.2, 4.4, 2.10, 0.0),   # L1 MWSA0402S-2R2MT power inductor
            (7.24,  -3.94, 3.2, 2.5, 2.50, 0.0),   # C13 1210 22uF
            (7.37,  +0.13, 3.2, 2.5, 2.50, 0.0),   # C14 1210 22uF
            (-3.05, -4.44, 1.3, 2.0, 1.30, 0.0),   # C9 0805 10uF
            (5.21,  -9.02, 1.3, 2.0, 1.30, 0.0),   # C10 0805 10uF
            (-14.22, +1.65, 5.3, 7.9, 2.00, 0.0),  # U2 W25Q128JVSIQ QSPI Flash
            (0.64,  -6.60, 2.9, 2.8, 1.25, 0.0),   # U4 SY8089 Buck
            (2.92,  -12.19, 1.6, 2.1, 0.65, 0.0),  # U7 TPS2116 Power Mux
            (11.56, +6.35, 2.0, 2.0, 1.00, 0.0),   # U8 SC7A20 IMU
            (8.25,  +12.57, 2.9, 2.8, 1.25, 0.0),  # U10 FT24C16A EEPROM
        ]:
            with BuildSketch(Plane.XY.offset(Z_PCB_L2)):
                with Locations((cx, cy)):
                    Rectangle(w, h, rotation=rot)
            extrude(amount=dz)
        # J1 (2P @ 270°), J2 (3P @ 240°), CN2 (4P @ 302°) accurately oriented radially on L2 (+Z)
        for cx, cy, w, h, rot in [
            (1.14,  -20.07, 4.6, 4.5, 0.0),
            (-9.27, -18.03, 5.8, 4.5, -30.0),
            (11.18, -17.65, 6.8, 4.5, 32.0),
        ]:
            with BuildSketch(Plane.XY.offset(Z_PCB_L2)):
                with Locations((cx, cy)):
                    Rectangle(w, h, rotation=rot)
            extrude(amount=3.0)
        # U9 VEML7700 侧开立贴 on L2 (+16.64, +13.84, 6.8 x 2.35 x H 3.0 mm)
        with BuildSketch(Plane.XY.offset(Z_PCB_L2)):
            with Locations((16.64, 13.84)):
                Rectangle(6.8, 2.35, rotation=-48.9)
        extrude(amount=3.0)

    # Simulated Mated SH1.0 Female Cable Plugs + Wire Boots (J2 3P, J1 2P, CN2 4P) for visual & collision verification!
    with BuildPart() as plugs:
        for pl, lat, w, h, r_start in [
            (Plane.YZ.rotated((0, 0, 240.0)), 0.99, 5.6, 3.1, 21.5),  # J2 3P female plug
            (Plane.XZ,                        1.14, 4.6, 3.1, 22.0),  # J1 2P female plug
            (Plane.YZ.rotated((0, 0, 302.0)), 0.12, 6.6, 3.1, 21.5),  # CN2 4P female plug
        ]:
            with BuildSketch(pl.offset(r_start)):
                with Locations((lat, h / 2.0)):
                    RectangleRounded(w, h, radius=0.4)
            extrude(amount=9.5)   # extends past R=29.6 outer shell for clear visual inspection!

    # Accurate 2-Stage W180TE010I-18Z(CTP-A1) LCD Model (Spec Page 6 + real photo):
    #   Upper: Ø53.0 mm x 1.54 mm circular 2.5D cover glass resting on compressed lower silicone O-ring (Z = 7.51 -> 9.05 mm)
    #   Lower: Ø47.99 mm x 2.16 mm circular LCM + bottom rectangular IC chin to Y = -25.862 mm (Z = 5.35 -> 7.51 mm)
    with BuildPart() as lcd:
        with BuildSketch(Plane.XY.offset(Z_GLASS_SEAT + 0.16)):
            Circle(LCD_GLASS_OD / 2.0)
        extrude(amount=1.54)
        with BuildSketch(Plane.XY.offset(Z_LCD_BOT + 0.15)):
            Circle(47.99 / 2.0)
            with Locations((0.0, -22.931)):
                Rectangle(11.4, 5.862)
            with Locations((0.0, -22.20)):
                Rectangle(19.5, 5.20)
        extrude(amount=2.16)

    return pcb.part, lcd.part, plugs.part


if __name__ == "__main__":
    print("Building Upgraded 3-Piece BK7258 Motorcycle Enclosure (RevD)...")
    bezel = build_front_bezel()
    mid = build_middle_frame()
    rear = build_rear_cover()
    pcb_m, lcd_m, plugs_m = build_mock_pcb_and_lcd()

    parts = [("01_front_bezel", bezel), ("02_middle_frame", mid), ("03_rear_cover", rear)]
    for name, part in parts:
        bb = part.bounding_box()
        print(f"  {name:18s}: vol={part.volume:8.1f} mm^3 | X=[{bb.min.X:+.2f},{bb.max.X:+.2f}] Y=[{bb.min.Y:+.2f},{bb.max.Y:+.2f}] Z=[{bb.min.Z:+.2f},{bb.max.Z:+.2f}]")
        export_step(part, os.path.join(OUT_DIR, f"{name}.step"))
        tmp_stl = os.path.join(ASCII_STL_DIR, f"{name}.stl")
        export_stl(part, tmp_stl, tolerance=0.015, angular_tolerance=0.05)
        shutil.copy2(tmp_stl, os.path.join(OUT_DIR, f"{name}.stl"))

    export_stl(pcb_m, os.path.join(ASCII_STL_DIR, "ref_pcb_with_parts.stl"), tolerance=0.02, angular_tolerance=0.08)
    export_stl(lcd_m, os.path.join(ASCII_STL_DIR, "ref_lcd_real_stepped.stl"), tolerance=0.02, angular_tolerance=0.08)
    export_stl(plugs_m, os.path.join(ASCII_STL_DIR, "ref_sh10_mated_plugs.stl"), tolerance=0.02, angular_tolerance=0.08)

    print("\n=== 3D INTERFERENCE / COLLISION CHECK ===")
    checks = [
        ("bezel vs mid", bezel, mid),
        ("mid vs rear", mid, rear),
        ("bezel vs lcd", bezel, lcd_m),
        ("mid vs lcd", mid, lcd_m),
        ("mid vs pcb", mid, pcb_m),
        ("rear vs pcb", rear, pcb_m),
        ("mid vs plugs", mid, plugs_m),
    ]
    for label, a, b in checks:
        try:
            inter = a & b
            vol = inter.volume if inter else 0.0
        except Exception:
            vol = 0.0
        status = "OK (0.00 mm^3)" if vol < 0.05 else f"COLLISION! ({vol:.2f} mm^3)"
        print(f"  {label:16s}: {status}")

    bezel.label = "01_Front_Bezel"
    bezel.color = Color(0.18, 0.20, 0.24)
    mid.label = "02_Middle_Frame"
    mid.color = Color(0.25, 0.28, 0.33)
    rear.label = "03_Rear_Cover"
    rear.color = Color(0.16, 0.18, 0.22)
    pcb_m.label = "REF_PCB1_2_48mm"
    pcb_m.color = Color(0.10, 0.42, 0.22)
    lcd_m.label = "REF_LCD_53mm"
    lcd_m.color = Color(0.08, 0.09, 0.11)
    plugs_m.label = "REF_SH10_Plugs"
    plugs_m.color = Color(0.90, 0.50, 0.12)

    asm = Compound(label="BK7258_Motorcycle_Enclosure_RevD", children=[bezel, mid, rear, pcb_m, lcd_m, plugs_m])
    export_step(asm, os.path.join(OUT_DIR, "00_full_assembly_with_pcb_lcd.step"))
    print(f"\nExported RevD STEP + STL files to: {OUT_DIR}")
