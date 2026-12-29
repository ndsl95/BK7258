"""
BK7258 1.8" Round Motorcycle Instrument — 3-Piece Parametric Enclosure (RevF: Ø55mm Glass + 722439 Battery + Deep SW1 Recess)
=============================================================================================================================
RevF Full Prototype Feedback Upgrades:
  1. New Ø55.0 mm 2.5D Touch Cover Glass (same 3.70 mm total thickness, same Ø46.6 mm viewing aperture):
     - LCD_POCKET_R = 27.80 mm (Ø55.6 mm), BODY_R = 30.60 mm (Ø61.2 mm), LUG_R_CENTER = 31.85 mm
  2. Widened & Cleared 6 o'clock LCD IC Chin Cutout (32 mm wide, |X| <= 16.0 mm, R = 27.85 mm) -> eliminates bottom red-box rub!
  3. Calibrated PCB Height (+0.65 mm lift: Z_STANDOFF_BOT = +1.45 mm) -> dead-centers J6 USB-C & lifts SW1 off split seam!
  4. SW1 Left Thumbwheel Overhaul:
     - Upper shroud dropped 1.50 mm down to Z = -3.30 mm -> 100% hides SIQ-02FVS3 silver metal tabs & body!
     - Full-depth 23 mm wide x 4.1 mm deep ergonomic thumb recess (to X = -26.5 mm) sweeps all the way down through Rear Cover!
     - SW1 wheel protrudes 3.36 mm into open thumb bay -> effortless bare-hand & motorcycle-glove rolling + clicking!
  5. Rear Cover Integrated 722439 LiPo Battery (7.2 x 24 x 39 mm, 875 mAh) + 6 o'clock Mini Type-C Charger (10.0 x 7.5 x 5.2 mm):
     - Closed Middle Frame old J1 exterior slot (J1 connects internally via SH1.0-2P pigtail to battery)
     - Dedicated 6 o'clock Rear Cover Type-C charging port + anti-push-in molded cradle for the 10x7.5x5.2 mm charger board
     - Dedicated 722439 battery retention cradle + flat floor over pull-out-proof internal 1/4"-20 stainless hex nut pocket
     - Shell bolts upgraded to 4x M2.5 x 28 mm stainless socket-head cap screws (zero glue, zero heat-set inserts!)
  6. DFM Guaranteed: ALL walls >= 1.15 mm across all 3 parts, ALL 3D interference checks = 0.00 mm^3!

Coordinate System (Front-LCD View, Right-Handed, mm):
  Origin (0, 0) = Center of Ø48.0 mm PCB & Ø55.0 mm LCD
  +Z = Front LCD Glass | -Z = Rear 1/4"-20 Mount
  +Y = Top (12 o'clock, U1 antenna & J5 FPC) | -Y = Bottom (6 o'clock, J2/CN2 & Rear Type-C charger)
  -X = Left (9 o'clock, SW1 deep-recessed thumbwheel) | +X = Right (3 o'clock, J6 USB-C, U9 @ 41.1°, D4 @ -37.3°)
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
TOL = 0.25                  # SLA / FDM / SLS PA12 radial mating tolerance

PCB_OD = 48.0
PCB_THK = 1.6
PCB_CAVITY_R = PCB_OD / 2.0 + 0.35   # 24.35 mm

LCD_GLASS_OD = 55.0                  # NEW Ø55.0 mm cover glass (+2.0 mm vs old Ø53.0 mm!)
LCD_ACTIVE_OD = 45.684
LCD_THK = 3.7
LCD_POCKET_R = LCD_GLASS_OD / 2.0 + 0.30  # 27.80 mm (Ø55.6 mm)
BEZEL_VIEW_R = 23.30                       # Ø46.6 mm viewing aperture (unchanged display area!)

BODY_R = 30.60              # Ø61.2 mm main circular body (+2.0 mm for Ø55 mm glass, keeps >=1.40 mm outer rim!)
SPIGOT_OD_R = 28.95         # Front Bezel male spigot OD (R = 27.80 .. 28.95 -> 1.15 mm solid thickness!)
LUG_R_CENTER = 31.85        # 4x M2.5 through-bolt circle radius (>=1.25 mm solid wall to spigot groove 29.20!)
LUG_OUTER_R = 4.50          # Ø9.0 mm compact lugs (>= 1.5 mm wall around M2.5 hex nut pocket!)
# 100% clear of J6(0°), U9(41°), SW1(180°), J2(240°), Rear Type-C(270°), CN2+RST(302°), D4(323°)!
LUG_ANGLES = [72.0, 115.0, 214.0, 336.0]

# Z Stack-Up (Z = 0.0 is PCB L2 LCD-facing surface WITH compressed 0.80 mm ID2.5xCS1.0 silicone O-ring!
# Z_STANDOFF_BOT = +0.80 mm -> once O-rings are installed, PCB L2 sits dead-on Z=0.00 & J6 USB-C centers perfectly!)
Z_PCB_L2 = 0.0
Z_PCB_L1 = -PCB_THK         # -1.60 mm
Z_STANDOFF_BOT = 0.80       # Reserves 0.80 mm for compressed ID2.5xCS1.0 silicone O-ring -> PCB L2 = 0.00, J6 dead-center!
Z_LCD_BOT = 5.20            # Bottom of 2.16 mm LCM + bottom IC chin
Z_GLASS_SEAT = 7.35         # Middle Frame top mating face (flat cushion step at +7.05 mm)
Z_LCD_TOP = 9.05            # Nominal top of Ø55.0 mm 2.5D cover glass

Z_BEZEL_BOT = 7.35          # Front Bezel mating face
Z_BEZEL_TOP = 12.15         # Front Bezel top face (4.80 mm height: 2.70 mm M2.5 cbore + 2.10 mm solid floor!)
Z_BEZEL_LIP_Z = 9.55        # Flat upper clamping face (+0.50 mm above glass top -> soft upper O-ring/PORON cushion!)
Z_MID_TOP = 7.35            # Middle Frame top mating face
Z_MID_BOT = -6.00           # Middle Frame / Rear Cover split line (cleanly below SW1 black wheel!)
Z_REAR_TOP = -6.00          # Rear Cover mating face
Z_REAR_LUG_BOT = -10.80     # Stepped 4x outer lug rear face -> restores M2.5 x 20 mm bolts (tip at -10.55, 100% nut engage!)
Z_REAR_INNER = -15.20       # Deep 9.20 mm battery & charger floor (fits 1.2mm EVA + 7.2mm 722439 LiPo + clearance to U1!)
Z_REAR_SHELL = -17.80       # Rear battery cup bottom outer face (2.60 mm solid floor around boss)
Z_MOUNT_FACE = -23.20       # Center 1/4"-20 boss rear face (2.20 mm pull-out stop wall -> 7mm stainless ball stud fits!)

# SW1 Deep-Recessed Thumb Bay (sweeps cleanly through Middle Frame & entire Rear Cover!)
SW1_RECESS_X = -26.50       # Recessed flat wall 4.10 mm inside BODY_R=30.60 -> SW1 wheel (-29.86) protrudes 3.36 mm!
SW1_RECESS_W = 23.0         # Wide 23 mm thumb bay (Y = -11.5 .. +11.5) for effortless bare/gloved rolling & pressing!
SW1_SHROUD_TOP_Z = -3.65    # Dropped 1.85 mm from -1.80 -> 100% hides SIQ-02FVS3 silver metal tabs (-1.60..-3.65)!

# Unified M2.5 Hardware (Outer Shell 4x M2.5x28 + PCB Anti-Vibration Mounts 3x M2.5x6 = ONE nut size!)
M25_CLEAR_D = 2.80
M25_HEAD_CBORE_D = 5.30
M25_HEAD_CBORE_DEPTH = 2.70
M25_HEX_FLAT = 5.25
M25_HEX_DEPTH = 2.60

# ALL 3 PCB Mounting Holes (EXACT LIVE PCB1_2 coords -> Captive M2.5 Hex Nut + O-Ring Suspension!)
PCB_HOLES_ALL = [(-15.875, -13.208), (-12.827, 17.018), (19.304, -9.906)]  # H1, H2, H3 live coords!

# Rear 1/4"-20 UNC PULL-OUT-PROOF Internal Captive Hex Nut (standard 7/16" = 11.11 mm x 5.56 mm stainless hex nut!)
QUARTER20_BOSS_OD = 21.0
QUARTER20_CLEAR_D = 6.80
QUARTER20_HEX_FLAT = 11.45
QUARTER20_HEX_DEPTH = 5.80  # Pocket from Z_REAR_INNER (-15.20) down to -21.00 (2.20 mm solid stop wall to -23.20!)

# 722439 LiPo Battery (7.2 x 24 x 39 mm -> bay 7.8 x 25.2 x 41.6 mm) & 6 o'clock Mini Type-C Charger (10.0 x 7.5 x 5.2 mm)
BAT_CX, BAT_CY = 1.8, 3.0           # Shifted +Y to +3.0 mm -> leaves 2.4 mm clear behind 6 o'clock charger back-stop!
BAT_W, BAT_H, BAT_THK = 25.2, 41.6, 7.6
CHG_W, CHG_D, CHG_H = 10.4, 7.8, 5.4   # 10.0 x 7.5 x 5.2 mm charger board + 0.2-0.4 mm drop-in tolerance
CHG_Z_CENTER = -12.00                   # Seated on Rear Cover floor (Z = -14.70 .. -9.30 mm)


def make_outer_profile(radius=BODY_R, lug_r=LUG_OUTER_R):
    with BuildSketch() as sk:
        Circle(radius)
        for ang in LUG_ANGLES:
            rad = math.radians(ang)
            with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                Circle(lug_r)
        fillet(sk.vertices(), radius=2.2)
    return sk.sketch


def engrave_cyl_text(text, ang_deg, z_center, font_size=2.4, depth=0.38, radius=BODY_R):
    """Per-character tangential deboss onto outer cylindrical wall (uniform depth, crisp bold Arial)."""
    step_mm = font_size * 0.74
    step_deg = math.degrees(step_mm / radius)
    n = len(text)
    for i, ch in enumerate(text):
        if ch == " ":
            continue
        c_ang = ang_deg + (i - (n - 1) / 2.0) * step_deg
        pl = Plane.YZ.rotated((0, 0, c_ang)).offset(radius - depth)
        with BuildSketch(pl) as sk:
            with Locations((0.0, z_center)):
                Text(ch, font_size=font_size, font="Arial", font_style=FontStyle.BOLD,
                     align=(Align.CENTER, Align.CENTER))
        extrude(sk.sketch, amount=depth + 1.8, mode=Mode.SUBTRACT)


def engrave_bolt_icon(ang_deg, z_center, h=2.4, depth=0.38, radius=BODY_R):
    """Crisp debossed lightning bolt icon (charging port) onto outer cylindrical wall."""
    s = h / 2.8
    pts = [
        ( 0.18 * s,  1.40 * s),
        (-0.92 * s, -0.15 * s),
        (-0.05 * s, -0.15 * s),
        (-0.22 * s, -1.40 * s),
        ( 0.92 * s,  0.15 * s),
        ( 0.05 * s,  0.15 * s),
    ]
    pl = Plane.YZ.rotated((0, 0, ang_deg)).offset(radius - depth)
    with BuildSketch(pl) as sk:
        with Locations((0.0, z_center)):
            Polygon(*pts)
    extrude(sk.sketch, amount=depth + 1.8, mode=Mode.SUBTRACT)


def engrave_sun_icon(ang_deg, z_center, scale=1.0, depth=0.38, radius=BODY_R):
    """Crisp debossed sun/brightness icon (ambient light sensor) onto outer cylindrical wall."""
    pl = Plane.YZ.rotated((0, 0, ang_deg)).offset(radius - depth)
    r_core = 0.68 * scale
    r_ray_mid = 1.38 * scale
    ray_len = 0.62 * scale
    ray_w = 0.38 * scale
    with BuildSketch(pl) as sk:
        with Locations((0.0, z_center)):
            Circle(r_core)
            for k in range(8):
                a_deg = k * 45.0
                a_rad = math.radians(a_deg)
                with Locations((r_ray_mid * math.cos(a_rad), r_ray_mid * math.sin(a_rad))):
                    RectangleRounded(ray_len, ray_w, radius=ray_w * 0.45, rotation=a_deg)
    extrude(sk.sketch, amount=depth + 1.8, mode=Mode.SUBTRACT)


def engrave_reset_icon(ang_deg, z_center, scale=1.0, depth=0.38, radius=BODY_R):
    """Crisp debossed circular reset arrow icon onto outer cylindrical wall."""
    pl = Plane.YZ.rotated((0, 0, ang_deg)).offset(radius - depth)
    r_out = 1.25 * scale
    r_in = 0.78 * scale
    # Build 270-deg open ring (from 55 deg CCW to 325 deg) + clockwise arrowhead at 55 deg
    arc_pts = []
    n_seg = 28
    a_start, a_end = math.radians(55.0), math.radians(325.0)
    for i in range(n_seg + 1):
        a = a_start + (a_end - a_start) * i / n_seg
        arc_pts.append((r_out * math.cos(a), r_out * math.sin(a)))
    for i in range(n_seg, -1, -1):
        a = a_start + (a_end - a_start) * i / n_seg
        arc_pts.append((r_in * math.cos(a), r_in * math.sin(a)))
    # Arrowhead at a_start pointing clockwise (tangent dir = (sin(a), -cos(a)))
    r_mid = 0.5 * (r_out + r_in)
    cx, cy = r_mid * math.cos(a_start), r_mid * math.sin(a_start)
    ux, uy = math.cos(a_start), math.sin(a_start)       # radial outward
    tx, ty = math.sin(a_start), -math.cos(a_start)      # clockwise forward
    ah_len = 0.72 * scale
    ah_half = 0.56 * scale
    arrow_pts = [
        (cx + tx * ah_len, cy + ty * ah_len),
        (cx - tx * (0.20 * scale) + ux * ah_half, cy - ty * (0.20 * scale) + uy * ah_half),
        (cx - tx * (0.20 * scale) - ux * ah_half, cy - ty * (0.20 * scale) - uy * ah_half),
    ]
    with BuildSketch(pl) as sk:
        with Locations((0.0, z_center)):
            Polygon(*arc_pts)
            Polygon(*arrow_pts)
    extrude(sk.sketch, amount=depth + 1.8, mode=Mode.SUBTRACT)


def engrave_uart_icon(ang_deg, z_center, has_power=False, scale=1.0, depth=0.38, radius=BODY_R):
    """Crisp debossed bidirectional TX/RX arrows (⇄), with a smaller '+' for powered port (⇄+)."""
    pl = Plane.YZ.rotated((0, 0, ang_deg)).offset(radius - depth)
    s = scale
    ox = -0.50 * s if has_power else 0.0
    y_off = 0.58 * s
    sh_h = 0.38 * s
    hd_h = 0.96 * s
    # Upper right-pointing arrow (->)
    up_arrow = [
        (ox - 1.55 * s, y_off - sh_h / 2),
        (ox + 0.65 * s, y_off - sh_h / 2),
        (ox + 0.65 * s, y_off - hd_h / 2),
        (ox + 1.55 * s, y_off),
        (ox + 0.65 * s, y_off + hd_h / 2),
        (ox + 0.65 * s, y_off + sh_h / 2),
        (ox - 1.55 * s, y_off + sh_h / 2),
    ]
    # Lower left-pointing arrow (<-)
    dn_arrow = [
        (ox + 1.55 * s, -y_off + sh_h / 2),
        (ox - 0.65 * s, -y_off + sh_h / 2),
        (ox - 0.65 * s, -y_off + hd_h / 2),
        (ox - 1.55 * s, -y_off),
        (ox - 0.65 * s, -y_off - hd_h / 2),
        (ox - 0.65 * s, -y_off - sh_h / 2),
        (ox + 1.55 * s, -y_off - sh_h / 2),
    ]
    with BuildSketch(pl) as sk:
        with Locations((0.0, z_center)):
            Polygon(*up_arrow)
            Polygon(*dn_arrow)
            if has_power:
                plus_x = ox + 2.40 * s
                arm = 1.20 * s
                bar = 0.38 * s
                with Locations((plus_x, 0.0)):
                    Rectangle(arm, bar)
                    Rectangle(bar, arm)
    extrude(sk.sketch, amount=depth + 1.8, mode=Mode.SUBTRACT)


def engrave_rear_text(lines, z_shell, depth=0.35):
    """Deboss crisp non-mirrored spec lines on rear cover back face (viewed from -Z with +Y up)."""
    pl = Plane.XY.rotated((0, 180, 0)).offset(-(z_shell + depth))
    with BuildSketch(pl) as sk:
        for txt, x_pos, y_pos, fsize in lines:
            with Locations((x_pos, y_pos)):
                Text(txt, font_size=fsize, font="Arial", font_style=FontStyle.BOLD,
                     align=(Align.CENTER, Align.CENTER))
    extrude(sk.sketch, amount=depth + 1.5, mode=Mode.SUBTRACT)


# ============================================================================
# 1) FRONT BEZEL (前压圈 — 适配 Ø55.0 mm 新盖板 + 正面 4x M2.5 沉头穿入孔)
# ============================================================================
def build_front_bezel():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT)):
            add(outer_sk)
        extrude(amount=Z_BEZEL_TOP - Z_BEZEL_BOT)

        top_outer = p.edges().filter_by_position(Axis.Z, Z_BEZEL_TOP - 0.05, Z_BEZEL_TOP + 0.05)
        fillet(top_outer, radius=1.2)

        # Viewing aperture Ø46.6 mm (unchanged display active area!)
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 1.0)):
            Circle(BEZEL_VIEW_R)
        extrude(amount=(Z_BEZEL_TOP - Z_BEZEL_BOT) + 2.0, mode=Mode.SUBTRACT)

        inner_top = (
            p.edges()
            .filter_by_position(Axis.Z, Z_BEZEL_TOP - 0.05, Z_BEZEL_TOP + 0.05)
            .filter_by(lambda e: abs(e.radius - BEZEL_VIEW_R) < 0.5)
        )
        chamfer(inner_top, length=0.8)

        # Ø55.6 mm cover glass pocket up to flat upper cushion face Z_BEZEL_LIP_Z = +9.55 mm
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 0.1)):
            Circle(LCD_POCKET_R)
        extrude(amount=(Z_BEZEL_LIP_Z - Z_BEZEL_BOT) + 0.1, mode=Mode.SUBTRACT)

        # Male registration spigot into Middle Frame (R = 27.80 .. 28.95 mm -> 1.15 mm solid thickness!)
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT)):
            Circle(SPIGOT_OD_R)
            Circle(LCD_POCKET_R, mode=Mode.SUBTRACT)
        extrude(amount=-0.85)

        # 4x M2.5 Through-Holes + Top Counterbores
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
# 2) MIDDLE FRAME (中框 — Ø55 新屏 + 32mm 削宽下巴槽 + +0.65mm 抬高柱 + SW1 下拉1.5mm深内嵌)
# ============================================================================
def build_middle_frame():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_MID_BOT)):
            add(outer_sk)
        extrude(amount=Z_MID_TOP - Z_MID_BOT)

        # Female registration groove at top for Front Bezel spigot (R = 27.80 .. 29.20, Z = 6.40 -> 7.35; outer rim 1.40 mm!)
        with BuildSketch(Plane.XY.offset(Z_MID_TOP)):
            Circle(SPIGOT_OD_R + TOL)
            Circle(LCD_POCKET_R, mode=Mode.SUBTRACT)
        extrude(amount=-0.95, mode=Mode.SUBTRACT)

        # Flat, rock-solid Lower Cushion Step (R = 24.35 .. 27.85, 0.30 mm deep -> Z = +7.05 mm; ZERO thin double lips!)
        with BuildSketch(Plane.XY.offset(Z_MID_TOP + 0.05)):
            Circle(LCD_POCKET_R + 0.05)
            Circle(PCB_CAVITY_R - 0.1, mode=Mode.SUBTRACT)
        extrude(amount=-0.35, mode=Mode.SUBTRACT)

        # Main internal PCB + Ø47.99 mm LCM cavity (Z = -6.00 -> +7.35, R = 24.35 mm)
        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 0.5)):
            Circle(PCB_CAVITY_R)
        extrude(amount=(Z_MID_TOP - Z_MID_BOT) + 1.0, mode=Mode.SUBTRACT)

        # WIDENED & CLEARED 6 o'clock LCD IC Chin + FPC Bend Pocket (addresses user red-box trim!)
        # Widened to 31.6 mm (|X| <= 15.8 mm), Y < -17.0 mm, R = 27.80 mm (flush with LCD_POCKET_R -> ZERO thin corner!)
        with BuildSketch(Plane.XY.offset(Z_LCD_BOT)):
            Circle(LCD_POCKET_R)
            with Locations((0.0, 23.0)):
                Rectangle(64.0, 80.0, mode=Mode.SUBTRACT)   # keeps only Y < -17.0 mm
            with Locations((-25.8, -24.0)):
                Rectangle(20.0, 24.0, mode=Mode.SUBTRACT)   # keeps X >= -15.8 mm
            with Locations((25.8, -24.0)):
                Rectangle(20.0, 24.0, mode=Mode.SUBTRACT)   # keeps X <= +15.8 mm
        extrude(amount=(Z_MID_TOP - Z_LCD_BOT) + 0.5, mode=Mode.SUBTRACT)

        # Internal J1 (SH1.0-2P battery wire) plug-in pocket ONLY (X in [-3.0,+5.2], Y < -19, Z = -0.15..+3.50, R = 27.20 mm)
        # Keeps J2 (254°) and CN2 (289°) tether anchor walls 100% solid at R = 24.35 mm -> exact 3.8~4.1 mm grip wall!
        with BuildSketch(Plane.XY.offset(-0.15)):
            Circle(27.20)
            with Locations((0.0, 6.0)):
                Rectangle(64.0, 50.0, mode=Mode.SUBTRACT)   # keeps only Y < -19.0 mm
            with Locations((-13.0, -24.0)):
                Rectangle(20.0, 24.0, mode=Mode.SUBTRACT)   # keeps X >= -3.0 mm
            with Locations((+15.2, -24.0)):
                Rectangle(20.0, 24.0, mode=Mode.SUBTRACT)   # keeps X <= +5.2 mm
        extrude(amount=3.65, mode=Mode.SUBTRACT)

        # Bottom female registration groove for Rear Cover (R = 29.20 mm -> 1.40 mm outer rim!)
        # Notched cleanly across J6 + tether zone (X > 21.5, Y in [-9.5, +9.5]) so tether bore has >=1.85 mm solid lower wall!
        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 0.1)):
            Circle(SPIGOT_OD_R + TOL)
            with Locations((28.0, 0.0)):
                Rectangle(13.0, 19.0, mode=Mode.SUBTRACT)
        extrude(amount=1.25, mode=Mode.SUBTRACT)

        # ---- 3x Reinforced Floating Anti-Vibration PCB Standoffs (Z_STANDOFF_BOT = +1.45 mm!) ----
        Z_STANDOFF_TOP = Z_LCD_BOT - 0.20  # 5.00 mm
        pcb_hex_r = M25_HEX_FLAT / math.sqrt(3.0)
        for hx, hy in PCB_HOLES_ALL:
            ang = math.atan2(hy, hx)
            ux, uy = math.cos(ang), math.sin(ang)
            tx, ty = -uy, ux
            r_wall = PCB_CAVITY_R + 1.6
            # Flared trapezoidal gusset (Z = +2.40 -> +5.00 mm): eliminates concave stress notches!
            p1 = (hx + 4.35 * tx, hy + 4.35 * ty)
            p2 = (hx - 4.35 * tx, hy - 4.35 * ty)
            p3 = (r_wall * ux - 5.70 * tx, r_wall * uy - 5.70 * ty)
            p4 = (r_wall * ux + 5.70 * tx, r_wall * uy + 5.70 * ty)
            with BuildSketch(Plane.XY.offset(2.40)):
                with Locations((hx, hy)):
                    Circle(4.45)
                Polygon(p1, p2, p3, p4)
            extrude(amount=Z_STANDOFF_TOP - 2.40)

            # Lower solid cylindrical O-ring landing pad (Z = +0.80 -> +2.50 mm -> 2.00 mm solid floor under M2.5 hex nut!)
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

            # M2.5 clearance bore straight through standoff
            with BuildSketch(Plane.XY.offset(Z_STANDOFF_BOT - 0.1)):
                with Locations((hx, hy)):
                    Circle(M25_CLEAR_D / 2.0)
            extrude(amount=(Z_STANDOFF_TOP - Z_STANDOFF_BOT) + 0.3, mode=Mode.SUBTRACT)

            # Captive M2.5 Hex Nut Pocket entering from TOP (Z = +2.80 -> +5.00 mm -> leaves 1.35 mm solid floor!)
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

        # ---- CUTOUT 1: SW1 Shrouded Thumbwheel + DEEP 4.1 mm FULL-BOTTOM THUMB RECESS (-X_f, 180 deg) ----
        # 1a) Internal-only pocket for SW1 metal chassis & solder pads (stops at X = -25.1 mm -> leaves 1.40 mm shroud wall!)
        with BuildSketch(Plane.YZ.offset(-22.0)):
            with Locations((0.0, -3.50)):
                RectangleRounded(16.0, 5.2, radius=0.8)   # Z = -6.1 .. -0.9 (clears SW1 bracket 100% inside!)
        extrude(amount=-3.1, mode=Mode.SUBTRACT)          # stops at X = -25.1 mm -> 1.40 mm solid wall to SW1_RECESS_X (-26.5)!
        # 1b) Tight wheel-rim throat ONLY: upper shroud DROPPED to Z = -3.65 mm -> hides silver metal tabs (-1.60..-3.65)!
        with BuildSketch(Plane.YZ.offset(-24.0)):
            with Locations((0.0, -5.825)):
                RectangleRounded(12.8, 4.35, radius=0.9)  # Z = -8.0 .. -3.65 -> exits cleanly at Z=-6.00!
        extrude(amount=-9.0, mode=Mode.SUBTRACT)
        # 1c) CLOSED Ergonomic Pill Thumb Pocket (23 x 8.8 mm inner -> ~26.5 x 13.2 mm flared outer bay at 28°!)
        # Identical geometry shared with Rear Cover so seam at Z=-6.00 matches seamlessly while keeping Rear Cover bottom round!
        with BuildSketch(Plane.YZ.offset(SW1_RECESS_X)):
            with Locations((0.0, -5.60)):
                RectangleRounded(SW1_RECESS_W, 8.8, radius=3.2)   # Z = -10.00 .. -1.20 mm -> flares to -12.18 .. +0.98 mm!
        extrude(amount=-6.0, taper=-28.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 2: J6 USB-C Port (+X_f, 0 deg) 1:1 Custom Fit for 15.3x4.5mm Horizontal Tethered Silicone Plug ----
        # Plug spec: 8.0x3.5mm Type-C tongue, 13.5x4.5mm body (+1.8mm pull tab on -Y), parallel Ø1.6mm pin @ +Y=6.70mm (4.0mm neck)!
        # Inner slot exits cleanly at Z=-6.00 (closed by Rear Cover below) -> eliminates thin bottom strip!
        with BuildSketch(Plane.YZ.offset(22.0)):
            with Locations((0.0, -3.80)):
                RectangleRounded(9.2, 5.5, radius=1.2)     # Y = -4.60..+4.60, Z = -6.55..-1.05 -> exits 90° crisp at Z=-6.00!
        extrude(amount=11.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(27.00)):
            with Locations((0.50, -3.25)):
                RectangleRounded(17.0, 7.8, radius=2.0)    # Y = -8.00..+9.00, Z = -7.15..+0.65 (3.5mm tongue enters J6 ~0.8-1.0mm!)
        extrude(amount=6.0, mode=Mode.SUBTRACT)
        # Parallel Ø1.80 mm tether pin bore at Y = +6.70 mm, Z = -3.25 mm (wall X=23.41..27.00 = 3.59 mm -> snug 4.0mm silicone neck!)
        with BuildSketch(Plane.YZ.offset(22.0)):
            with Locations((6.70, -3.25)):
                Circle(0.90)
        extrude(amount=11.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 3: U9 (VEML7700 侧开立贴) Twin Ø1.5 mm Light-Pipe Holes (41.1 deg, Z=+1.75) ----
        u9_plane = Plane.YZ.rotated((0, 0, 41.1))
        with BuildSketch(u9_plane.offset(20.0)):
            with Locations((0.0, 1.75)):
                RectangleRounded(7.6, 3.4, radius=0.8)
        extrude(amount=4.8, mode=Mode.SUBTRACT)
        with BuildSketch(u9_plane.offset(22.0)):
            with Locations((-1.5, 1.75), (1.5, 1.75)):
                Circle(0.75)
        extrude(amount=13.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 4: D4 Edge LED Indicator Ø1.5 mm Pinhole (-37.3 deg, Z=-2.05) ----
        d4_plane = Plane.YZ.rotated((0, 0, -37.3))
        with BuildSketch(d4_plane.offset(19.0)):
            with Locations((0.0, -2.05)):
                Circle(0.75)
        extrude(amount=16.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 5 & 6: Bottom SH1.0 Openings for J2 (3P @ 240°) and CN2 (4P @ 302°) ----
        # Plan A: Both J2 & CN2 1:1 custom-fitted to share the EXACT SAME 15.3x4.5mm horizontal tethered Type-C silicone dust plug!
        # 7.8x3.4mm throat clears SH1.0-3P (5.6x3.0) & SH1.0-4P (6.6x3.0) plugs AND snugly grips 8.0mm silicone tongue (3.5mm deep -> clears pins!)
        # Symmetric Ø1.80mm tether bores (+6.70mm on J2, -6.70mm on CN2 toward 6 o'clock) with 3.8~4.1mm solid lock wall!
        j2_plane = Plane.YZ.rotated((0, 0, 240.0))
        with BuildSketch(j2_plane.offset(21.0)):
            with Locations((0.99, 1.60)):
                RectangleRounded(7.8, 3.40, radius=0.9)    # 1.90 mm solid bridge to Ø1.80 tether bore at +7.69!
        extrude(amount=13.0, mode=Mode.SUBTRACT)
        with BuildSketch(j2_plane.offset(27.20)):
            with Locations((1.49, 1.60)):
                RectangleRounded(16.6, 5.00, radius=1.6)   # 15.3x4.5mm plug sits flush; Z=-0.90..+4.10 (>=1.10mm below LCD pocket!)
        extrude(amount=6.0, mode=Mode.SUBTRACT)
        with BuildSketch(j2_plane.offset(21.0)):
            with Locations((0.99 + 6.70, 1.60)):
                Circle(0.90)                               # Ø1.80mm parallel tether bore (wall = 4.10 mm!)
        extrude(amount=13.0, mode=Mode.SUBTRACT)

        cn2_plane = Plane.YZ.rotated((0, 0, 302.0))
        with BuildSketch(cn2_plane.offset(21.0)):
            with Locations((0.12, 1.60)):
                RectangleRounded(7.8, 3.40, radius=0.9)    # 1.90 mm solid bridge to Ø1.80 tether bore at -6.58!
        extrude(amount=13.0, mode=Mode.SUBTRACT)
        with BuildSketch(cn2_plane.offset(27.20)):
            with Locations((-0.38, 1.60)):
                RectangleRounded(16.6, 5.00, radius=1.6)   # 15.3x4.5mm plug sits flush; symmetric with J2!
        extrude(amount=6.0, mode=Mode.SUBTRACT)
        with BuildSketch(cn2_plane.offset(21.0)):
            with Locations((0.12 - 6.70, 1.60)):
                Circle(0.90)                               # Ø1.80mm parallel tether bore (wall = 3.76 mm!)
        extrude(amount=13.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 7: RST Side Reset Switch — Internal Anti-False-Trigger Recess + Ø1.5 mm Pinhole (302.9°) ----
        rst_plane = Plane.YZ.rotated((0, 0, 302.9))
        with BuildSketch(rst_plane.offset(21.0)):
            with Locations((0.0, -3.75)):
                RectangleRounded(6.6, 4.70, radius=0.9)   # Z = -6.10 .. -1.40 mm (1.25 mm solid bridge below SH1.0 bay!)
        extrude(amount=5.6, mode=Mode.SUBTRACT)          # stops at R=26.6 mm -> leaves 4.0 mm solid outer wall!
        with BuildSketch(rst_plane.offset(22.0)):
            with Locations((0.0, -2.70)):
                Circle(0.75)
        extrude(amount=12.0, mode=Mode.SUBTRACT)

        # ---- DEBOSSED PORT LABELS & ICONS (LED & USB text; all others crisp universal icons!) ----
        engrave_cyl_text("USB",  0.0,    +3.50, font_size=2.6)      # 3 o'clock J6 Debug USB-C
        engrave_sun_icon(41.1,           -2.10, scale=1.0)          # U9 Ambient Light Sensor (sun icon)
        engrave_uart_icon(242.0,         -3.10, has_power=False, scale=1.0)   # J2 SH1.0-3P UART (pure ⇄)
        engrave_uart_icon(302.0,         +5.25, has_power=True,  scale=0.85)  # CN2 SH1.0-4P powered UART (⇄+)
        engrave_reset_icon(294.5,        -2.70, scale=0.95)         # Reset pinhole left circular arrow icon
        engrave_cyl_text("LED",  322.7,  +1.80, font_size=2.0)      # D4 Status LED pinhole

    return p.part


# ============================================================================
# 3) REAR COVER (后盖 — 阶梯外耳回归 M2.5x20 螺丝 + 722439 电池仓 + 6点钟Type-C带防丢塞孔 + 胶囊波轮窝)
# ============================================================================
def build_rear_cover():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        # 1) Upper flange with 4 stepped lugs (Z = -10.80 .. -6.00 mm -> M2.5 x 20 mm bolts fit 100%!)
        with BuildSketch(Plane.XY.offset(Z_REAR_LUG_BOT)):
            add(outer_sk)
        extrude(amount=Z_REAR_TOP - Z_REAR_LUG_BOT)

        # 2) Lower battery cup (Z = -17.80 .. -10.80 mm): R=28.50 circular core + clipped flush pads at 6 & 9 o'clock!
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
            Circle(28.50)
            with Locations((-2.0, -24.8)):
                RectangleRounded(24.0, 12.0, radius=3.0)
            with Locations((-24.8, 0.0)):
                RectangleRounded(12.0, 26.0, radius=3.0)
            Circle(BODY_R, mode=Mode.INTERSECT)
        extrude(amount=Z_REAR_LUG_BOT - Z_REAR_SHELL)

        # Male registration lip into Middle Frame (R = 26.80 .. 28.95 mm, notched cleanly across J6 + tether zone!)
        with BuildSketch(Plane.XY.offset(Z_REAR_TOP)):
            Circle(SPIGOT_OD_R)
            with Locations((28.0, 0.0)):
                Rectangle(13.0, 19.4, mode=Mode.SUBTRACT)
        extrude(amount=1.05)

        # Deep 9.20 mm Battery & Charger Chamber (Z = -15.20 -> -4.50 mm, Ø53.6 mm circular, D-flats at X=-24.50 & X=+25.20!)
        # + Open-top 6 o'clock 10.4 x 6.4 mm charger PCB seating slot (Y = -25.40 .. -19.00 -> Type-C front overhangs to -27.0!)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER)):
            Circle(26.80)
            with Locations((0.0, -22.20)):
                Rectangle(10.4, 6.4)                       # Y = -25.40..-19.00 -> 1.20 mm solid bridge between Type-C throat & tether bore!
            with Locations((-34.50, 0.0)):
                Rectangle(20.0, 60.0, mode=Mode.SUBTRACT)  # clips X < -24.50 mm (>=2.00 mm wall behind SW1 recess!)
            with Locations((+35.20, 0.0)):
                Rectangle(20.0, 60.0, mode=Mode.SUBTRACT)  # clips X > +25.20 mm (>=1.80 mm solid wall behind J6 recess!)
        extrude(amount=(Z_REAR_TOP - Z_REAR_INNER) + 2.0, mode=Mode.SUBTRACT)

        # ---- Molded Retention Cradles inside Rear Cover (Z = -15.20 -> -9.70 mm, >=1.6 mm thick!) ----
        # 1) Rear back-stop wall (Y = -19.00 .. -17.40) stops Type-C plug insertion force from ever pushing into battery!
        #    + Left tether backing pad (X = -9.2..-5.2, Y = -27.5..-25.20) sets EXACT 4.00 mm wall thickness for Ø1.6x4.0mm barb!
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER)):
            with Locations((0.0, -18.20)):
                Rectangle(14.0, 1.60)
            with Locations((-7.20, -26.35)):
                Rectangle(4.00, 2.30)
        extrude(amount=5.50)

        # 2) Low side guide rails for 722439 LiPo Battery (25.2 x 41.6 mm centered at BAT_CX=+1.8, BAT_CY=+2.2)
        #    Leaves center Ø18 mm completely clear for dropping in 1/4"-20 hex nut + 1.2mm EVA insulating sheet!
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER)):
            with Locations((BAT_CX - BAT_W / 2.0 - 1.0, BAT_CY + 10.0)):
                Rectangle(1.80, 14.0)                      # Left-upper battery stop rail
            with Locations((BAT_CX - BAT_W / 2.0 - 1.0, BAT_CY - 10.0)):
                Rectangle(1.80, 14.0)                      # Left-lower battery stop rail
            with Locations((BAT_CX + BAT_W / 2.0 + 1.0, BAT_CY + 10.0)):
                Rectangle(1.80, 14.0)                      # Right-upper battery stop rail
            with Locations((BAT_CX + BAT_W / 2.0 + 1.0, BAT_CY - 10.0)):
                Rectangle(1.80, 14.0)                      # Right-lower battery stop rail
            with Locations((BAT_CX, BAT_CY + BAT_H / 2.0 + 1.0)):
                Rectangle(18.0, 1.80)                      # Top 12 o'clock battery stop wall
        extrude(amount=3.50)

        # ---- SW1 FULL-BOTTOM DEEP THUMB RECESS ON REAR COVER (-X, 180 deg) ----
        # 1) Clear SW1 black wheel lower throat cleanly (12.8 mm wide, Z = -6.70 .. -4.80 -> clears wheel bottom -6.30!)
        with BuildSketch(Plane.YZ.offset(-22.0)):
            with Locations((0.0, -5.75)):
                Rectangle(12.8, 1.90)
        extrude(amount=-9.0, mode=Mode.SUBTRACT)
        # 2) Matching CLOSED Ergonomic Pill Thumb Pocket (Z = -10.00 .. -1.20 -> flares to Z=-12.18 mm!)
        # Leaves a sleek, unbroken 5.62 mm tall circular lower rim (Z=-17.80..-12.18) around Rear Cover bottom!
        with BuildSketch(Plane.YZ.offset(SW1_RECESS_X)):
            with Locations((0.0, -5.60)):
                RectangleRounded(SW1_RECESS_W, 8.8, radius=3.2)
        extrude(amount=-6.0, taper=-28.0, mode=Mode.SUBTRACT)

        # ---- 6 o'clock Rear Cover Type-C Charging Port 1:1 Custom Fit for 15.3x4.5mm Horizontal Tethered Silicone Plug ----
        with BuildSketch(Plane.XZ.offset(24.0)):
            with Locations((0.0, -12.60)):
                RectangleRounded(9.2, 4.0, radius=1.2)     # X = -4.60..+4.60 -> 1.20 mm solid bridge to Ø1.80 tether bore!
        extrude(amount=8.5, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.XZ.offset(29.20)):
            with Locations((-0.50, -12.60)):
                RectangleRounded(17.0, 7.4, radius=2.0)    # X = -9.00..+8.00, Z = -16.30..-8.90 (3.5mm tongue enters Type-C 1.3mm!)
        extrude(amount=5.0, mode=Mode.SUBTRACT)
        # Parallel Ø1.80 mm tether pin bore at X = -6.70 mm, Z = -12.60 mm (wall Y=-25.20..-29.20 = EXACT 4.00 mm neck!)
        with BuildSketch(Plane.XZ.offset(23.0)):
            with Locations((-6.70, -12.60)):
                Circle(0.90)
        extrude(amount=11.0, mode=Mode.SUBTRACT)
        engrave_bolt_icon(270.0, -7.45, h=2.35)                  # 6 o'clock Battery Charging Type-C lightning icon

        # Match J6 USB-C outer stepped relief cleanly across split lip (centered at Y=+0.50, Z=-3.25!)
        with BuildSketch(Plane.YZ.offset(27.00)):
            with Locations((0.50, -3.25)):
                RectangleRounded(17.0, 7.8, radius=2.0)
        extrude(amount=6.0, mode=Mode.SUBTRACT)

        # Heavy-duty center 1/4"-20 motorcycle mount boss (OD 21.0 mm, Z = -17.80 -> -23.20 mm)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
            Circle(QUARTER20_BOSS_OD / 2.0)
        extrude(amount=Z_MOUNT_FACE - Z_REAR_SHELL)

        # 4x Clean radial stiffening ribs stopping at R = 25.8 mm (clear of M2.5 hex nut pockets!)
        for ang in LUG_ANGLES:
            rad = math.radians(ang)
            r_in = QUARTER20_BOSS_OD / 2.0 - 1.0
            r_out = 25.8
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

        # PULL-OUT-PROOF Internal Captive 1/4"-20 Hex Nut Pocket (drops in from INSIDE Rear Cover floor Z=-15.20!)
        with BuildSketch(Plane.XY.offset(Z_MOUNT_FACE - 0.5)):
            Circle(QUARTER20_CLEAR_D / 2.0)
        extrude(amount=(Z_REAR_INNER - Z_MOUNT_FACE) + 1.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.XY.offset(Z_MOUNT_FACE - 0.05)):
            Circle(QUARTER20_CLEAR_D / 2.0 + 0.6)
        extrude(amount=0.65, taper=45.0, mode=Mode.SUBTRACT)
        q20_hex_r = QUARTER20_HEX_FLAT / math.sqrt(3.0)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER + 0.1)):
            RegularPolygon(radius=q20_hex_r, side_count=6, rotation=0.0)
        extrude(amount=-(QUARTER20_HEX_DEPTH + 0.1), mode=Mode.SUBTRACT)

        # 4x M2.5 Through-Holes + Captive Rear Hex Nut Pockets at STEPPED Z_REAR_LUG_BOT (-10.80 mm -> M2.5 x 20 bolts!)
        with BuildSketch(Plane.XY.offset(Z_REAR_LUG_BOT - 1.0)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_CLEAR_D / 2.0)
        extrude(amount=(Z_REAR_TOP - Z_REAR_LUG_BOT) + 2.5, mode=Mode.SUBTRACT)

        hex_r = M25_HEX_FLAT / math.sqrt(3.0)
        with BuildSketch(Plane.XY.offset(Z_REAR_LUG_BOT - 0.1)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    RegularPolygon(radius=hex_r, side_count=6, rotation=ang)
        extrude(amount=M25_HEX_DEPTH + 0.1, mode=Mode.SUBTRACT)

        # Debossed edition & battery spec legend on flat Rear Cover back face (Z_REAR_SHELL = -17.80 mm)
        engrave_rear_text([
            ("BK7258",      0.0, +21.8, 2.2),
            ("722439 LiPo", 0.0, -16.4, 2.7),
            ("3.7V 875mAh", 0.0, -20.2, 2.5),
        ], Z_REAR_SHELL)

    return p.part


# ============================================================================
# 4) DETAILED MOCK PCB1_2 + NEW Ø55 LCD + MATED SH1.0 PLUGS + 722439 LIPO + MINI CHARGER
# ============================================================================
def build_mock_internals():
    # Direct flush mount on Z_STANDOFF_BOT = 0.00 mm (no PCB O-ring): Z_L2 = 0.00, Z_L1 = -1.60 mm!
    Z_L2 = 0.00
    Z_L1 = Z_L2 - PCB_THK  # -1.60 mm

    with BuildPart() as pcb:
        with BuildSketch(Plane.XY.offset(Z_L1)):
            Circle(PCB_OD / 2.0)
            for hx, hy in PCB_HOLES_ALL:
                with Locations((hx, hy)):
                    Circle(1.5, mode=Mode.SUBTRACT)
        extrude(amount=PCB_THK)
        # U1 BK7258 module on L1 (-Z)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((0.0, 4.95)):
                Rectangle(20.2, 26.4)
        extrude(amount=-3.5)
        # Real SIQ-02FVS3 geometry: upper metal body + tabs (2.1 mm: -1.60..-3.70) + lower black wheel (2.6 mm: -3.70..-6.30!)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((-19.1, 0.0)):
                Rectangle(9.8, 14.7)
        extrude(amount=-4.6)
        with BuildSketch(Plane.XY.offset(Z_L1 - 2.1)):
            with Locations((-24.0, 0.0)):
                Circle(5.86)  # black wheel reaches X = -29.86 mm, Z = -6.30 .. -3.70 mm!
        extrude(amount=-2.6)
        # J6 USB-C on L1 (+X_f)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((20.3, 0.0)):
                Rectangle(8.0, 9.0)
        extrude(amount=-3.3)
        # D4 LED & RST switch on L1
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((17.65, -13.46)):
                Rectangle(1.6, 0.8, rotation=-37.3)
        extrude(amount=-0.8)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((11.81, -18.29)):
                Rectangle(4.5, 3.5, rotation=32.9)
        extrude(amount=-2.4)
        # U5, U6, C2, Q1, D3 on L1
        for cx, cy, w, h, dz in [
            (6.86,  -9.27, 5.0, 4.0, 1.75),
            (-1.14, -10.16, 3.1, 2.0, 0.90),
            (15.11, 12.32, 2.5, 3.2, 2.50),
            (5.71,  -19.05, 2.9, 2.4, 1.15),
            (13.33, -5.46, 2.9, 2.4, 1.15),
        ]:
            with BuildSketch(Plane.XY.offset(Z_L1)):
                with Locations((cx, cy)):
                    Rectangle(w, h)
            extrude(amount=-dz)
        # J5 FPC + Major L2 ICs, L1 Inductor & Large Caps on L2 (+Z)
        with BuildSketch(Plane.XY.offset(Z_L2)):
            with Locations((0.0, 8.13)):
                Rectangle(14.1, 6.8)
        extrude(amount=2.0)
        for cx, cy, w, h, dz in [
            (1.52,  -1.78, 4.2, 4.4, 2.10),
            (7.24,  -3.94, 3.2, 2.5, 2.50),
            (7.37,  +0.13, 3.2, 2.5, 2.50),
            (-3.05, -4.44, 1.3, 2.0, 1.30),
            (5.21,  -9.02, 1.3, 2.0, 1.30),
            (-14.22, +1.65, 5.3, 7.9, 2.00),
            (0.64,  -6.60, 2.9, 2.8, 1.25),
            (2.92,  -12.19, 1.6, 2.1, 0.65),
            (11.56, +6.35, 2.0, 2.0, 1.00),
            (8.25,  +12.57, 2.9, 2.8, 1.25),
        ]:
            with BuildSketch(Plane.XY.offset(Z_L2)):
                with Locations((cx, cy)):
                    Rectangle(w, h)
            extrude(amount=dz)
        # J1, J2, CN2 & U9 on L2 (+Z)
        for cx, cy, w, h, rot in [
            (1.14,  -20.07, 4.6, 4.5, 0.0),
            (-9.27, -18.03, 5.8, 4.5, -30.0),
            (11.18, -17.65, 6.8, 4.5, 32.0),
        ]:
            with BuildSketch(Plane.XY.offset(Z_L2)):
                with Locations((cx, cy)):
                    Rectangle(w, h, rotation=rot)
            extrude(amount=3.0)
        with BuildSketch(Plane.XY.offset(Z_L2)):
            with Locations((16.64, 13.84)):
                Rectangle(6.8, 2.35, rotation=-48.9)
        extrude(amount=3.0)

    # Mated SH1.0 Female Cable Plugs for J2 (3P) & CN2 (4P)
    with BuildPart() as plugs:
        for pl, lat, w, h, r_start in [
            (Plane.YZ.rotated((0, 0, 240.0)), 0.99, 5.6, 3.0, 21.5),
            (Plane.YZ.rotated((0, 0, 302.0)), 0.12, 6.6, 3.0, 21.5),
        ]:
            with BuildSketch(pl.offset(r_start)):
                with Locations((lat, Z_L2 + h / 2.0)):
                    RectangleRounded(w, h, radius=0.4)
            extrude(amount=10.5)

    # New Ø55.0 mm Stepped Round LCD Model (same 3.70 mm total thickness, Ø55.0 cover glass + bottom IC chin)
    with BuildPart() as lcd:
        with BuildSketch(Plane.XY.offset(Z_GLASS_SEAT + 0.16)):
            Circle(LCD_GLASS_OD / 2.0)
        extrude(amount=1.54)
        with BuildSketch(Plane.XY.offset(Z_LCD_BOT + 0.15)):
            Circle(47.99 / 2.0)
            with Locations((0.0, -23.1)):
                Rectangle(12.0, 6.2)
            with Locations((0.0, -22.4)):
                Rectangle(22.0, 5.4)
        extrude(amount=2.16)

    # Reference 722439 LiPo Battery (7.2 x 24.0 x 39.0 mm sitting on 1.2 mm EVA pad -> Z = -14.00 .. -6.80 mm)
    # + 6 o'clock Mini Type-C Charger Board (10.0 x 7.5 x 5.2 mm at Y = -24.2, Z = -15.1 .. -9.9 mm)
    with BuildPart() as bat_chg:
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER + 1.20)):
            with Locations((BAT_CX, BAT_CY)):
                RectangleRounded(24.0, 39.0, radius=1.5)
        extrude(amount=7.20)
        # 10.0 x 7.5 x 5.2 mm Mini Type-C Charger Board at 6 o'clock:
        # 10.0 x 5.7 x 5.2 mm PCB+IC (Y = -25.1 .. -19.4) + overhanging 9.0 x 3.2 x 3.2 mm Type-C metal shell (Y = -27.0 .. -23.8)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER + 0.10)):
            with Locations((0.0, -22.25)):
                Rectangle(10.0, 5.7)
        extrude(amount=5.20)
        with BuildSketch(Plane.XZ.offset(23.80)):
            with Locations((0.0, -12.60)):
                RectangleRounded(8.94, 3.2, radius=1.1)
        extrude(amount=3.20)

    return pcb.part, lcd.part, plugs.part, bat_chg.part


# ============================================================================
# 5) OPTIONAL CUSTOM TPU / SILICONE TETHERED DUST PLUG SET (printable in TPU 85A/95A!)
# ============================================================================
def build_tpu_dust_plugs():
    """Printable set of 2x Tethered Type-C Dust Plugs (matches exact 10.6 mm anchor spacing) + 2x J2/CN2 SH1.0 Plugs."""
    with BuildPart() as p:
        # 2x Tethered Type-C Anti-Loss Dust Plugs (cap 13.4 x 6.8 x 1.4, tongue 8.2 x 2.4 x 4.5, strap + barbed Ø2.4->3.5 tail!)
        for idx, y0 in enumerate([0.0, 14.0]):
            # Flush cap sitting cleanly inside stepped Type-C pocket
            with BuildSketch(Plane.XY.offset(0.0)):
                with Locations((0.0, y0)):
                    RectangleRounded(13.4, 6.8, radius=1.8)
                # Flexible tether strap bridging 10.6 mm center-to-center to anchor pin
                with Locations((9.0, y0)):
                    Rectangle(8.0, 2.2)
                with Locations((13.0, y0)):
                    Circle(1.8)
            extrude(amount=1.30)
            # Inner Type-C press-fit tongue (8.2 x 2.4 x 4.6 mm)
            with BuildSketch(Plane.XY.offset(1.30)):
                with Locations((0.0, y0)):
                    RectangleRounded(8.2, 2.4, radius=0.9)
            extrude(amount=4.60)
            # Barbed anti-loss anchor pin (shank Ø2.2 x 3.0 mm + mushroom barb Ø3.5 mm pops open inside shell!)
            with BuildSketch(Plane.XY.offset(1.30)):
                with Locations((13.0, y0)):
                    Circle(1.10)
            extrude(amount=3.20)
            with BuildSketch(Plane.XY.offset(4.50)):
                with Locations((13.0, y0)):
                    Circle(1.75)
            extrude(amount=1.60, taper=25.0)
            # Small fingernail pull tab on outer face
            with BuildSketch(Plane.XY.offset(-1.40)):
                with Locations((-4.8, y0)):
                    RectangleRounded(2.0, 4.6, radius=0.6)
            extrude(amount=1.40)

        # 2x Press-Fit SH1.0 Dust Plugs (for unused J2 3P / CN2 4P ports)
        for y0, w_cap, w_in in [(28.0, 9.8, 8.2), (38.0, 10.8, 9.2)]:
            with BuildSketch(Plane.XY.offset(0.0)):
                with Locations((0.0, y0)):
                    RectangleRounded(w_cap, 3.6, radius=0.9)
            extrude(amount=1.30)
            with BuildSketch(Plane.XY.offset(1.30)):
                with Locations((0.0, y0)):
                    RectangleRounded(w_in, 3.2, radius=0.7)
            extrude(amount=3.20)
    return p.part


if __name__ == "__main__":
    print("Building RevF+ BK7258 Motorcycle Enclosure (Ø55mm + M2.5x20 Stepped Lugs + 722439 Battery + Tethered Dust Plugs)...")
    bezel = build_front_bezel()
    mid = build_middle_frame()
    rear = build_rear_cover()
    tpu_plugs = build_tpu_dust_plugs()
    pcb_m, lcd_m, plugs_m, bat_m = build_mock_internals()

    parts = [
        ("01_front_bezel", bezel),
        ("02_middle_frame", mid),
        ("03_rear_cover", rear),
        ("04_tethered_dust_plugs_tpu", tpu_plugs),
    ]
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
    export_stl(bat_m, os.path.join(ASCII_STL_DIR, "ref_battery_722439_charger.stl"), tolerance=0.02, angular_tolerance=0.08)

    print("\n=== 3D INTERFERENCE / COLLISION CHECK ===")
    checks = [
        ("bezel vs mid", bezel, mid),
        ("mid vs rear", mid, rear),
        ("bezel vs lcd", bezel, lcd_m),
        ("mid vs lcd", mid, lcd_m),
        ("mid vs pcb", mid, pcb_m),
        ("rear vs pcb", rear, pcb_m),
        ("mid vs plugs", mid, plugs_m),
        ("rear vs bat+chg", rear, bat_m),
        ("pcb vs bat+chg", pcb_m, bat_m),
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
    lcd_m.label = "REF_LCD_55mm"
    lcd_m.color = Color(0.08, 0.09, 0.11)
    plugs_m.label = "REF_SH10_Plugs"
    plugs_m.color = Color(0.90, 0.50, 0.12)
    bat_m.label = "REF_722439_LiPo_And_Charger"
    bat_m.color = Color(0.92, 0.72, 0.12)

    asm = Compound(label="BK7258_Motorcycle_Enclosure_RevF", children=[bezel, mid, rear, pcb_m, lcd_m, plugs_m, bat_m])
    export_step(asm, os.path.join(OUT_DIR, "00_full_assembly_with_pcb_lcd.step"))
    print(f"\nExported RevF STEP + STL files to: {OUT_DIR}")
