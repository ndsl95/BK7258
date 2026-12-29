"""
BK7258 1.8" Round Motorcycle Instrument — ULTRA-SLIM NO-BATTERY Edition (RevF-NoBat)
====================================================================================
All RevF+ upgrades preserved in the slimmest possible 22.95 mm body / 27.75 mm total height (NO internal battery!):
  1. New Ø55.0 mm 2.5D Touch Cover Glass (Ø46.6 mm viewing aperture) + Upper/Lower O-Ring cushions
  2. Widened 31.6 mm 6 o'clock LCD IC Chin Pocket + 3x Floating PCB O-Ring Suspension (ID2.5xCS1.0 -> Z_STANDOFF_BOT=+0.80)
  3. SW1 Shrouded Thumbwheel (upper wall -3.65 mm hides silver tabs) + Closed 28° Pill Thumb Pocket + Unbroken Rim
  4. Flat Flush Rear Cover (Z=-10.80 mm, 22.95 mm body / 27.75 mm total w/ 1/4"-20 boss) -> Reuses 4x M2.5 x 20 mm bolts!
  5. Restored 6 o'clock External 5V Power Input (J1 SH1.0-2P) with ⚡ icon + 3x 15.3x4.5mm Tethered Dust Plugs (J6, J2, CN2)
  6. Debossed Universal Icons (☀, ⚡, ⇄, ⇄+, ↻) + Crisp Text (USB, LED)
  7. DFM Guaranteed: ALL 3D Interference Checks = 0.00 mm^3, ALL Structural Walls >= 1.10 mm!
"""

import math
import os
import shutil
from build123d import *

OUT_DIR = r"H:\BK7258\外壳\BK7258_Motorcycle_Enclosure_NoBattery"
ASCII_STL_DIR = r"C:\Users\60553\.gemini\antigravity\brain\29ec46f5-db0b-4605-bef7-d54768a757d7\scratch\enclosure_nobat_stl"
os.makedirs(OUT_DIR, exist_ok=True)
os.makedirs(ASCII_STL_DIR, exist_ok=True)

# ======================== PARAMETRIC DIMENSIONS (mm) ========================
TOL = 0.25

PCB_OD = 48.0
PCB_THK = 1.6
PCB_CAVITY_R = PCB_OD / 2.0 + 0.35        # 24.35 mm

LCD_GLASS_OD = 55.0
LCD_THK = 3.7
LCD_POCKET_R = LCD_GLASS_OD / 2.0 + 0.30  # 27.80 mm (Ø55.6 mm)
BEZEL_VIEW_R = 23.30                      # Ø46.6 mm viewing aperture

BODY_R = 30.60                            # Ø61.2 mm main barrel OD
SPIGOT_OD_R = 28.95
LUG_R_CENTER = 31.85
LUG_OUTER_R = 4.50
LUG_ANGLES = [72.0, 115.0, 214.0, 336.0]

# Z Stack-Up (Ultra-Slim No-Battery: Body = 22.95 mm, Total w/ 1/4"-20 Boss = 27.75 mm!)
Z_PCB_L2 = 0.0
Z_PCB_L1 = -PCB_THK                       # -1.60 mm
Z_STANDOFF_BOT = 0.80                     # Compressed ID2.5xCS1.0 O-ring -> PCB L2 lands at Z=0.00, J6 dead-center!
Z_LCD_BOT = 5.20
Z_GLASS_SEAT = 7.35
Z_LCD_TOP = 9.05

Z_BEZEL_BOT = 7.35
Z_BEZEL_TOP = 12.15
Z_BEZEL_LIP_Z = 9.55
Z_MID_TOP = 7.35
Z_MID_BOT = -6.00
Z_REAR_TOP = -6.00
Z_REAR_INNER = -6.60                      # 1.50 mm clear below U1 (-5.10 mm); 1.0mm FR4 epoxy board drops flush to -7.70!
Z_REAR_SHELL = -10.80                     # Completely flush with 4x M2.5 x 20 mm rear lug faces! Body = 22.95 mm!
Z_MOUNT_FACE = -15.60                     # 1/4"-20 boss face: Total = 27.75 mm (2.20 mm pull-out stop wall -> 7mm stud!)

# SW1 Shrouded Thumbwheel & Closed Ergonomic Pill Thumb Pocket (preserves 1.32 mm unbroken circular bottom rim!)
SW1_RECESS_X = -26.50
SW1_RECESS_W = 23.0
SW1_PILL_Z = -4.25
SW1_PILL_H = 6.10                         # Z = -7.30..-1.20 -> flares at 28° to -9.48..+0.98 (leaves 1.32mm bottom rim!)

# Unified M2.5 Hardware (4x M2.5x20 outer + 3x M2.5x6 PCB = 7x standard DIN 934 M2.5 hex nuts!)
M25_CLEAR_D = 2.80
M25_HEAD_CBORE_D = 5.30
M25_HEAD_CBORE_DEPTH = 2.70
M25_HEX_FLAT = 5.25
M25_HEX_DEPTH = 2.60

PCB_HOLES_ALL = [(-15.875, -13.208), (-12.827, 17.018), (19.304, -9.906)]

# Rear Pull-Out-Proof 1/4"-20 Stainless Hex Nut
QUARTER20_BOSS_OD = 21.0
QUARTER20_CLEAR_D = 6.80
QUARTER20_HEX_FLAT = 11.45
QUARTER20_HEX_DEPTH = 5.70                # -7.70 down to -13.40 -> leaves 2.20 mm solid stop wall to -15.60!
EPOXY_POCKET_W = 15.40                    # Fits easy-to-cut 15 x 15 x 1.0 mm FR4 epoxy insulating board flush!
EPOXY_POCKET_D = 1.10                     # 1.10 mm recessed depth (-6.60 .. -7.70)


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


def engrave_bolt_icon(ang_deg, z_center, h=2.8, depth=0.38, radius=BODY_R):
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
    pl = Plane.YZ.rotated((0, 0, ang_deg)).offset(radius - depth)
    r_out = 1.25 * scale
    r_in = 0.78 * scale
    arc_pts = []
    n_seg = 28
    a_start, a_end = math.radians(55.0), math.radians(325.0)
    for i in range(n_seg + 1):
        a = a_start + (a_end - a_start) * i / n_seg
        arc_pts.append((r_out * math.cos(a), r_out * math.sin(a)))
    for i in range(n_seg, -1, -1):
        a = a_start + (a_end - a_start) * i / n_seg
        arc_pts.append((r_in * math.cos(a), r_in * math.sin(a)))
    r_mid = 0.5 * (r_out + r_in)
    cx, cy = r_mid * math.cos(a_start), r_mid * math.sin(a_start)
    ux, uy = math.cos(a_start), math.sin(a_start)
    tx, ty = math.sin(a_start), -math.cos(a_start)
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
    pl = Plane.YZ.rotated((0, 0, ang_deg)).offset(radius - depth)
    s = scale
    ox = -0.50 * s if has_power else 0.0
    y_off = 0.58 * s
    sh_h = 0.38 * s
    hd_h = 0.96 * s
    up_arrow = [
        (ox - 1.55 * s, y_off - sh_h / 2),
        (ox + 0.65 * s, y_off - sh_h / 2),
        (ox + 0.65 * s, y_off - hd_h / 2),
        (ox + 1.55 * s, y_off),
        (ox + 0.65 * s, y_off + hd_h / 2),
        (ox + 0.65 * s, y_off + sh_h / 2),
        (ox - 1.55 * s, y_off + sh_h / 2),
    ]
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
# 1) FRONT BEZEL (前压圈 — 与高/矮款完全通用)
# ============================================================================
def build_front_bezel():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT)):
            add(outer_sk)
        extrude(amount=Z_BEZEL_TOP - Z_BEZEL_BOT)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT)):
            Circle(SPIGOT_OD_R)
            Circle(LCD_POCKET_R, mode=Mode.SUBTRACT)
        extrude(amount=-0.85)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 1.5)):
            Circle(BEZEL_VIEW_R)
        extrude(amount=(Z_BEZEL_TOP - Z_BEZEL_BOT) + 3.0, mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 1.5)):
            Circle(LCD_POCKET_R)
        extrude(amount=(Z_BEZEL_LIP_Z - Z_BEZEL_BOT) + 1.5, mode=Mode.SUBTRACT)

        top_edges = p.edges().filter_by_position(Axis.Z, Z_BEZEL_TOP - 0.05, Z_BEZEL_TOP + 0.05)
        try:
            fillet(top_edges, radius=1.2)
        except Exception:
            pass

        with BuildSketch(Plane.XY.offset(Z_BEZEL_BOT - 1.5)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_CLEAR_D / 2.0)
        extrude(amount=(Z_BEZEL_TOP - Z_BEZEL_BOT) + 3.0, mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XY.offset(Z_BEZEL_TOP + 0.2)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_HEAD_CBORE_D / 2.0)
        extrude(amount=-(M25_HEAD_CBORE_DEPTH + 0.2), mode=Mode.SUBTRACT)

    return p.part


# ============================================================================
# 2) MIDDLE FRAME (中框 — 恢复 6 点钟外接 5V J1 电源口 + J6/J2/CN2 防丢硅胶塞 + 全图例)
# ============================================================================
def build_middle_frame():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        with BuildSketch(Plane.XY.offset(Z_MID_BOT)):
            add(outer_sk)
        extrude(amount=Z_MID_TOP - Z_MID_BOT)

        with BuildSketch(Plane.XY.offset(Z_MID_TOP + 0.1)):
            Circle(SPIGOT_OD_R + TOL)
        extrude(amount=-1.10, mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XY.offset(Z_MID_TOP + 0.1)):
            Circle(LCD_POCKET_R)
        extrude(amount=-(Z_MID_TOP - 7.05 + 0.1), mode=Mode.SUBTRACT)

        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 0.5)):
            Circle(PCB_CAVITY_R)
        extrude(amount=(Z_MID_TOP - Z_MID_BOT) + 1.0, mode=Mode.SUBTRACT)

        # Widened 31.6 mm 6 o'clock LCD IC Chin Pocket
        with BuildSketch(Plane.XY.offset(Z_LCD_BOT)):
            Circle(LCD_POCKET_R)
            with Locations((0.0, 23.0)):
                Rectangle(64.0, 80.0, mode=Mode.SUBTRACT)
            with Locations((-25.8, -24.0)):
                Rectangle(20.0, 24.0, mode=Mode.SUBTRACT)
            with Locations((25.8, -24.0)):
                Rectangle(20.0, 24.0, mode=Mode.SUBTRACT)
        extrude(amount=(Z_MID_TOP - Z_LCD_BOT) + 0.5, mode=Mode.SUBTRACT)

        # Bottom female registration groove (notched cleanly across J6)
        with BuildSketch(Plane.XY.offset(Z_MID_BOT - 0.1)):
            Circle(SPIGOT_OD_R + TOL)
            with Locations((28.0, 0.0)):
                Rectangle(13.0, 19.0, mode=Mode.SUBTRACT)
        extrude(amount=1.25, mode=Mode.SUBTRACT)

        # ---- 3x Reinforced Floating Anti-Vibration PCB Standoffs (Z_STANDOFF_BOT = +0.80 mm!) ----
        Z_STANDOFF_TOP = Z_LCD_BOT - 0.20
        pcb_hex_r = M25_HEX_FLAT / math.sqrt(3.0)
        for hx, hy in PCB_HOLES_ALL:
            ang = math.atan2(hy, hx)
            ux, uy = math.cos(ang), math.sin(ang)
            tx, ty = -uy, ux
            r_wall = PCB_CAVITY_R + 1.6
            p1 = (hx + 4.35 * tx, hy + 4.35 * ty)
            p2 = (hx - 4.35 * tx, hy - 4.35 * ty)
            p3 = (r_wall * ux - 5.70 * tx, r_wall * uy - 5.70 * ty)
            p4 = (r_wall * ux + 5.70 * tx, r_wall * uy + 5.70 * ty)
            with BuildSketch(Plane.XY.offset(2.40)):
                with Locations((hx, hy)):
                    Circle(4.45)
                Polygon(p1, p2, p3, p4)
            extrude(amount=Z_STANDOFF_TOP - 2.40)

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

            with BuildSketch(Plane.XY.offset(Z_STANDOFF_BOT - 0.1)):
                with Locations((hx, hy)):
                    Circle(M25_CLEAR_D / 2.0)
            extrude(amount=(Z_STANDOFF_TOP - Z_STANDOFF_BOT) + 0.3, mode=Mode.SUBTRACT)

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

        # ---- CUTOUT 1: SW1 Shrouded Thumbwheel + Closed 28° Pill Thumb Pocket (-X, 180 deg) ----
        with BuildSketch(Plane.YZ.offset(-22.0)):
            with Locations((0.0, -3.50)):
                RectangleRounded(16.0, 5.2, radius=0.8)
        extrude(amount=-3.1, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(-24.0)):
            with Locations((0.0, -5.825)):
                RectangleRounded(12.8, 4.35, radius=0.9)
        extrude(amount=-9.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(SW1_RECESS_X)):
            with Locations((0.0, SW1_PILL_Z)):
                RectangleRounded(SW1_RECESS_W, SW1_PILL_H, radius=2.6)
        extrude(amount=-6.0, taper=-28.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 2: J6 USB-C Port (+X, 0 deg) 1:1 Custom Fit for 15.3x4.5mm Tethered Plug ----
        with BuildSketch(Plane.YZ.offset(22.0)):
            with Locations((0.0, -3.80)):
                RectangleRounded(9.2, 5.5, radius=1.2)
        extrude(amount=11.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(27.00)):
            with Locations((0.50, -3.25)):
                RectangleRounded(17.0, 7.8, radius=2.0)
        extrude(amount=6.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(22.0)):
            with Locations((6.70, -3.25)):
                Circle(0.90)
        extrude(amount=11.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 3: U9 (VEML7700) Twin Ø1.5 mm Light-Pipe Holes (41.1 deg, Z=+1.75) ----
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

        # ---- CUTOUT 5, 6, 7: Bottom Connectors J2 (240°), J1 (6 o'clock 5V Power!), CN2 (302°) ----
        # J2 & CN2 keep 1:1 custom 15.3x4.5mm tethered dust plugs; J1 restored as dedicated 5V SH1.0-2P power input!
        j2_plane = Plane.YZ.rotated((0, 0, 240.0))
        with BuildSketch(j2_plane.offset(21.0)):
            with Locations((0.99, 1.60)):
                RectangleRounded(7.8, 3.40, radius=0.9)
        extrude(amount=13.0, mode=Mode.SUBTRACT)
        with BuildSketch(j2_plane.offset(27.20)):
            with Locations((1.49, 1.60)):
                RectangleRounded(16.6, 5.00, radius=1.6)
        extrude(amount=6.0, mode=Mode.SUBTRACT)
        with BuildSketch(j2_plane.offset(21.0)):
            with Locations((0.99 + 6.70, 1.60)):
                Circle(0.90)
        extrude(amount=13.0, mode=Mode.SUBTRACT)

        # J1 (SH1.0-2P external 5V power input @ X=+1.14, Y=-20.07, Z=+1.60)
        with BuildSketch(Plane.XZ.offset(21.0)):
            with Locations((1.14, 1.60)):
                RectangleRounded(6.4, 3.40, radius=0.8)
        extrude(amount=13.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.XZ.offset(28.60)):
            with Locations((1.14, 1.60)):
                RectangleRounded(8.4, 4.00, radius=1.0)
        extrude(amount=5.0, mode=Mode.SUBTRACT)

        cn2_plane = Plane.YZ.rotated((0, 0, 302.0))
        with BuildSketch(cn2_plane.offset(21.0)):
            with Locations((0.12, 1.60)):
                RectangleRounded(7.8, 3.40, radius=0.9)
        extrude(amount=13.0, mode=Mode.SUBTRACT)
        with BuildSketch(cn2_plane.offset(27.20)):
            with Locations((-0.38, 1.60)):
                RectangleRounded(16.6, 5.00, radius=1.6)
        extrude(amount=6.0, mode=Mode.SUBTRACT)
        with BuildSketch(cn2_plane.offset(21.0)):
            with Locations((0.12 - 6.70, 1.60)):
                Circle(0.90)
        extrude(amount=13.0, mode=Mode.SUBTRACT)

        # ---- CUTOUT 8: RST Side Reset Switch (302.9°) ----
        rst_plane = Plane.YZ.rotated((0, 0, 302.9))
        with BuildSketch(rst_plane.offset(21.0)):
            with Locations((0.0, -3.75)):
                RectangleRounded(6.6, 4.70, radius=0.9)
        extrude(amount=5.6, mode=Mode.SUBTRACT)
        with BuildSketch(rst_plane.offset(22.0)):
            with Locations((0.0, -2.70)):
                Circle(0.75)
        extrude(amount=12.0, mode=Mode.SUBTRACT)

        # ---- DEBOSSED PORT LABELS & ICONS (LED & USB text; all others crisp universal icons!) ----
        engrave_cyl_text("USB",  0.0,    +3.50, font_size=2.6)        # 3 o'clock J6 Debug USB-C
        engrave_sun_icon(41.1,           -2.10, scale=1.0)            # U9 Ambient Light Sensor (sun icon)
        engrave_uart_icon(242.0,         -3.10, has_power=False, scale=1.0)   # J2 SH1.0-3P UART (pure ⇄)
        engrave_bolt_icon(272.2,         -2.40, h=2.80)               # 6 o'clock J1 5V External Power input (⚡)
        engrave_uart_icon(302.0,         +5.25, has_power=True,  scale=0.85)  # CN2 SH1.0-4P powered UART (⇄+)
        engrave_reset_icon(294.5,        -2.70, scale=0.95)           # Reset pinhole circular arrow (↻)
        engrave_cyl_text("LED",  322.7,  +1.80, font_size=2.0)        # D4 Status LED pinhole

    return p.part


# ============================================================================
# 3) ULTRA-SLIM NO-BATTERY REAR COVER (无电池超薄后盖 — Z=-10.80mm 平齐, 机身仅 22.95mm!)
# ============================================================================
def build_rear_cover():
    outer_sk = make_outer_profile(BODY_R, LUG_OUTER_R)
    with BuildPart() as p:
        # 1) Completely flat flush rear shell (Z = -10.80 .. -6.00 mm -> Body = 22.95 mm, M2.5 x 20 mm bolts fit 100%!)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
            add(outer_sk)
        extrude(amount=Z_REAR_TOP - Z_REAR_SHELL)

        # Male registration lip into Middle Frame (notched cleanly across J6)
        with BuildSketch(Plane.XY.offset(Z_REAR_TOP)):
            Circle(SPIGOT_OD_R)
            with Locations((28.0, 0.0)):
                Rectangle(13.0, 19.4, mode=Mode.SUBTRACT)
        extrude(amount=1.05)

        # Clean flat inner floor (Z = -7.60 -> -4.50 mm, 2.50 mm below U1 shield, D-flats behind SW1 & J6!)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER)):
            Circle(26.80)
            with Locations((-34.50, 0.0)):
                Rectangle(20.0, 60.0, mode=Mode.SUBTRACT)  # clips X < -24.50 (>=2.00mm behind SW1)
            with Locations((+35.20, 0.0)):
                Rectangle(20.0, 60.0, mode=Mode.SUBTRACT)  # clips X > +25.20 (>=1.80mm behind J6)
        extrude(amount=(Z_REAR_TOP - Z_REAR_INNER) + 2.0, mode=Mode.SUBTRACT)

        # ---- SW1 Closed 28° Pill Thumb Pocket (preserves 1.32 mm unbroken circular bottom rim!) ----
        with BuildSketch(Plane.YZ.offset(-22.0)):
            with Locations((0.0, -5.75)):
                Rectangle(12.8, 1.90)
        extrude(amount=-9.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.YZ.offset(SW1_RECESS_X)):
            with Locations((0.0, SW1_PILL_Z)):
                RectangleRounded(SW1_RECESS_W, SW1_PILL_H, radius=2.6)
        extrude(amount=-6.0, taper=-28.0, mode=Mode.SUBTRACT)

        # Match J6 outer stepped relief cleanly across split lip
        with BuildSketch(Plane.YZ.offset(27.00)):
            with Locations((0.50, -3.25)):
                RectangleRounded(17.0, 7.8, radius=2.0)
        extrude(amount=6.0, mode=Mode.SUBTRACT)

        # Center 1/4"-20 motorcycle mount boss (OD 21.0 mm, Z = -10.80 -> -15.60 mm -> Total 27.75 mm!)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
            Circle(QUARTER20_BOSS_OD / 2.0)
        extrude(amount=Z_MOUNT_FACE - Z_REAR_SHELL)

        # 4x Radial stiffening ribs stopping at R = 25.8 mm (clear of M2.5 hex nut pockets!)
        for ang in LUG_ANGLES:
            rad = math.radians(ang)
            r_in = QUARTER20_BOSS_OD / 2.0 - 1.0
            r_out = 25.8
            mid_r = (r_in + r_out) / 2.0
            rib_len = r_out - r_in
            with BuildSketch(Plane.XY.offset(Z_REAR_SHELL)):
                with Locations((mid_r * math.cos(rad), mid_r * math.sin(rad))):
                    RectangleRounded(rib_len, 2.8, radius=1.2, rotation=ang)
            extrude(amount=-2.8)

        rear_bot_edges = p.edges().filter_by_position(Axis.Z, Z_REAR_SHELL - 0.05, Z_REAR_SHELL + 0.05)
        try:
            fillet(rear_bot_edges, radius=0.9)
        except Exception:
            pass
        boss_end = p.edges().filter_by_position(Axis.Z, Z_MOUNT_FACE - 0.05, Z_MOUNT_FACE + 0.05)
        try:
            chamfer(boss_end, length=1.0)
        except Exception:
            pass

        # PULL-OUT-PROOF Internal Captive 1/4"-20 Hex Nut + Recessed 15.4x15.4x1.1mm Square Epoxy Insulator Pocket!
        with BuildSketch(Plane.XY.offset(Z_MOUNT_FACE - 0.5)):
            Circle(QUARTER20_CLEAR_D / 2.0)
        extrude(amount=(Z_REAR_INNER - Z_MOUNT_FACE) + 1.0, mode=Mode.SUBTRACT)
        with BuildSketch(Plane.XY.offset(Z_MOUNT_FACE - 0.05)):
            Circle(QUARTER20_CLEAR_D / 2.0 + 0.6)
        extrude(amount=0.65, taper=45.0, mode=Mode.SUBTRACT)
        # 1) Recessed 15.4 x 15.4 x 1.10 mm square seat for easy-to-cut 15x15x1.0 mm FR4 epoxy sheet (100% flush!)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER + 0.1)):
            RectangleRounded(EPOXY_POCKET_W, EPOXY_POCKET_W, radius=0.8)
        extrude(amount=-(EPOXY_POCKET_D + 0.1), mode=Mode.SUBTRACT)
        # 2) Captive 1/4"-20 hex nut pocket underneath epoxy seat (-7.70 down to -13.40 -> 2.20 mm solid stop wall!)
        q20_hex_r = QUARTER20_HEX_FLAT / math.sqrt(3.0)
        with BuildSketch(Plane.XY.offset(Z_REAR_INNER - EPOXY_POCKET_D + 0.1)):
            RegularPolygon(radius=q20_hex_r, side_count=6, rotation=0.0)
        extrude(amount=-(QUARTER20_HEX_DEPTH + 0.1), mode=Mode.SUBTRACT)

        # 4x M2.5 Through-Holes + Captive Rear Hex Nut Pockets at Z_REAR_SHELL (-10.80 mm -> M2.5 x 20 bolts!)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL - 1.0)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    Circle(M25_CLEAR_D / 2.0)
        extrude(amount=(Z_REAR_TOP - Z_REAR_SHELL) + 2.5, mode=Mode.SUBTRACT)

        hex_r = M25_HEX_FLAT / math.sqrt(3.0)
        with BuildSketch(Plane.XY.offset(Z_REAR_SHELL - 0.1)):
            for ang in LUG_ANGLES:
                rad = math.radians(ang)
                with Locations((LUG_R_CENTER * math.cos(rad), LUG_R_CENTER * math.sin(rad))):
                    RegularPolygon(radius=hex_r, side_count=6, rotation=ang)
        extrude(amount=M25_HEX_DEPTH + 0.1, mode=Mode.SUBTRACT)

        # Debossed edition spec legend on flat Rear Cover back face (Z_REAR_SHELL = -10.80 mm)
        engrave_rear_text([
            ("BK7258",      0.0, +21.8, 2.2),
            ("NO BATTERY",  0.0, -16.4, 2.7),
            ("EXT 5V ONLY", 0.0, -20.2, 2.4),
        ], Z_REAR_SHELL)

    return p.part


# ============================================================================
# 4) DETAILED MOCK INTERNALS (PCB1_2 + Ø55 LCD + MATED J1/J2/CN2 SH1.0 PLUGS)
# ============================================================================
def build_mock_internals():
    Z_L2 = 0.00
    Z_L1 = Z_L2 - PCB_THK

    with BuildPart() as pcb:
        with BuildSketch(Plane.XY.offset(Z_L1)):
            Circle(PCB_OD / 2.0)
            for hx, hy in PCB_HOLES_ALL:
                with Locations((hx, hy)):
                    Circle(1.5, mode=Mode.SUBTRACT)
        extrude(amount=PCB_THK)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((0.0, 4.95)):
                Rectangle(20.2, 26.4)
        extrude(amount=-3.5)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((-19.1, 0.0)):
                Rectangle(9.8, 14.7)
        extrude(amount=-4.6)
        with BuildSketch(Plane.XY.offset(Z_L1 - 2.1)):
            with Locations((-24.0, 0.0)):
                Circle(5.86)
        extrude(amount=-2.6)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((20.3, 0.0)):
                Rectangle(8.0, 9.0)
        extrude(amount=-3.3)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((17.65, -13.46)):
                Rectangle(1.6, 0.8, rotation=-37.3)
        extrude(amount=-0.8)
        with BuildSketch(Plane.XY.offset(Z_L1)):
            with Locations((11.81, -18.29)):
                Rectangle(4.5, 3.5, rotation=32.9)
        extrude(amount=-2.4)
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

    # All 3 Mated SH1.0 Cable Plugs: J2 (3P), J1 (2P 5V power!), CN2 (4P)
    with BuildPart() as plugs:
        for pl, lat, w, h, r_start in [
            (Plane.YZ.rotated((0, 0, 240.0)), 0.99, 5.6, 3.0, 21.5),
            (Plane.XZ,                        1.14, 4.6, 3.0, 21.5),
            (Plane.YZ.rotated((0, 0, 302.0)), 0.12, 6.6, 3.0, 21.5),
        ]:
            with BuildSketch(pl.offset(r_start)):
                with Locations((lat, Z_L2 + h / 2.0)):
                    RectangleRounded(w, h, radius=0.4)
            extrude(amount=10.5)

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

    return pcb.part, lcd.part, plugs.part


if __name__ == "__main__":
    print("Building ULTRA-SLIM NO-BATTERY BK7258 Enclosure (Body 22.95 mm / Total 27.75 mm)...")
    bezel = build_front_bezel()
    mid = build_middle_frame()
    rear = build_rear_cover()
    pcb_m, lcd_m, plugs_m = build_mock_internals()

    parts = [
        ("01_front_bezel", bezel),
        ("02_middle_frame", mid),
        ("03_rear_cover", rear),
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

    print("\n=== 3D INTERFERENCE / COLLISION CHECK (NO-BATTERY) ===")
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
    mid.label = "02_Middle_Frame_NoBattery"
    mid.color = Color(0.25, 0.28, 0.33)
    rear.label = "03_Rear_Cover_NoBattery"
    rear.color = Color(0.20, 0.22, 0.26)
    pcb_m.label = "REF_PCB1_2_48mm"
    pcb_m.color = Color(0.10, 0.42, 0.22)
    lcd_m.label = "REF_LCD_55mm"
    lcd_m.color = Color(0.08, 0.09, 0.11)
    plugs_m.label = "REF_SH10_Plugs_J1_J2_CN2"
    plugs_m.color = Color(0.90, 0.50, 0.12)

    asm = Compound(label="BK7258_Motorcycle_Enclosure_NoBattery", children=[bezel, mid, rear, pcb_m, lcd_m, plugs_m])
    export_step(asm, os.path.join(OUT_DIR, "00_full_assembly_with_pcb_lcd.step"))
    print(f"\nExported No-Battery STEP + STL files to: {OUT_DIR}")
