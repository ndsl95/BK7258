#!/usr/bin/env python3
"""Build GitHub Pages site for ndsl95/BK7258 with all 108 themes and full detail subpages."""
import html
import json
import re
import shutil
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "_site"
ROUND66 = ROOT / "doc/round66/assets"
ROUND66_HOME_ANIM = ROOT / "doc/showcase/round66/home"
ROUND66_SHEETS = ROOT / "doc/showcase/round66/sheets"
FREE_DIALS_OVERVIEW = ROOT / "doc/bk7258-free-dials-20261214/overview.jpg"
NAMES_JS = ROOT / "doc/bk7258-free-dials-20261214/names.js"

# Exact order of the 40 themes rendered in overview.jpg (see gallery.cjs)
FREE_DIALS_IDS = [i for i in range(1, 43) if i not in (32, 40)]

FIVE_PAGE = {1, 32, 40}

FEATURED_EXTRA = {
    1: [
        ("doc/starry-five/firmware/scene21-2x.webp", "星月夜 Scene21 动态预览（0 → 120 → 0 km/h）", True),
        ("doc/starry-five/firmware/scene21-home.png", "主仪表静帧", True),
        ("doc/starry-five/firmware/startup.png", "启动动画", True),
        ("doc/starry-five/firmware/scene21-settings.png", "显示设置", True),
        ("doc/starry-five/firmware/attitude.png", "驻车姿态", False),
        ("doc/starry-five/firmware/lists.png", "四行设备列表", False),
        ("doc/starry-five/firmware/more.png", "更多页面", False),
        ("doc/starry-five/firmware/overview.png", "五页总览", False),
    ],
    32: [
        ("doc/showcase/animations/fuchun.gif", "富春山居图竹叶随速点亮动图", True),
        ("doc/landscape-five/32/32.png", "主仪表静帧", True),
        ("doc/landscape-five/32/startup.png", "启动画面", True),
        ("doc/landscape-five/32/attitude.png", "驻车姿态", False),
        ("doc/landscape-five/32/lists.png", "设备与菜单列表", False),
        ("doc/landscape-five/32/more.png", "设置与更多页面", False),
        ("doc/landscape-five/32/navigation.png", "五页导航图", False),
        ("doc/landscape-five/32/overview.png", "五页总览", False),
    ],
    40: [
        ("doc/showcase/animations/kaifeng.gif", "凯风快晴火山随速喷发动图", True),
        ("doc/landscape-five/40/40.png", "主仪表静帧", True),
        ("doc/landscape-five/40/startup.png", "启动画面", True),
        ("doc/landscape-five/40/attitude.png", "驻车姿态", False),
        ("doc/landscape-five/40/lists.png", "设备与菜单列表", False),
        ("doc/landscape-five/40/more.png", "设置与更多页面", False),
        ("doc/landscape-five/40/navigation.png", "五页导航图", False),
        ("doc/landscape-five/40/overview.png", "五页总览", False),
    ],
}

SHEET_GROUPS = [
    ("43-60", list(range(43, 61))),
    ("61-66", list(range(61, 67))),
    ("67-78", list(range(67, 79))),
    ("79-84", list(range(79, 85))),
    ("85-90", list(range(85, 91))),
    ("91-96", list(range(91, 97))),
    ("97-102", list(range(97, 103))),
    ("103-108", list(range(103, 109))),
]

MAIN_PAGE_LABELS = [
    ("p01", "仪表首页"),
    ("p02", "电池保护板"),
    ("p03", "保护板连接"),
    ("p04", "控制器连接"),
    ("p05", "温度与故障"),
    ("p06", "显示设置"),
]

EXTRA_PAGE_LABELS = [
    ("p00", "启动加载"),
    ("p07", "动效满幅车速"),
    ("p08", "驻车姿态"),
]

CAT_LABELS = {
    "five": "五页主推",
    "art": "名画与艺术",
    "anime": "经典动漫",
    "car": "汽车品牌",
    "moto": "摩托品牌",
    "female": "花卉/珠宝/萌系/国风",
}


def category_of(tid: int) -> str:
    if tid in FIVE_PAGE:
        return "five"
    if 2 <= tid <= 42:
        return "art"
    if 43 <= tid <= 60:
        return "anime"
    if 61 <= tid <= 66:
        return "car"
    if 67 <= tid <= 78:
        return "moto"
    return "female"


def load_free_names() -> dict[int, str]:
    text = NAMES_JS.read_text(encoding="utf-8")
    return {int(k): v for k, v in re.findall(r'"(\d+)":\s*"([^"]+)"', text)}


def slice_round66_sheets() -> dict[int, list[tuple[str, str, bool]]]:
    """Slice all 9 individual 360x360 pages for themes 43..108 from sheets/*-{main,extra}.webp."""
    result: dict[int, list[tuple[str, str, bool]]] = {tid: [] for tid in range(43, 109)}
    # Measured exact geometry across all sheets:
    # row pitch = 398 px, col pitch = 402 px, first col x ≈ 332, first row y ≈ 221, cell 360x360
    ROW_PITCH = 398
    COL_PITCH = 402
    CELL = 360
    COL_X0 = 332
    ROW_Y0 = 221

    def detect_grid_origin(img: Image.Image) -> tuple[int, int]:
        # Sample background at (10, 400) and find exact left/top rim of first circle
        # (starting below the header divider line at y=205 so title text is skipped).
        w, h = img.size
        px = img.load()
        bg = px[10, ROW_Y0 + 180]
        def diff(c):
            return abs(c[0] - bg[0]) + abs(c[1] - bg[1]) + abs(c[2] - bg[2])
        # Find exact left edge of first circle along its middle horizontal line
        ymid = ROW_Y0 + 180
        x_start = COL_X0
        for x in range(max(260, COL_X0 - 40), min(w - 1, COL_X0 + 40)):
            if diff(px[x, ymid]) > 22:
                x_start = x
                break
        # Find exact top edge of first circle below the header rule (y >= 205)
        xmid = x_start + 180
        y_start = ROW_Y0
        for y in range(205, min(h - 1, 255)):
            if diff(px[xmid, y]) > 28:
                y_start = y
                break
        return x_start, y_start

    for stem, ids in SHEET_GROUPS:
        main_img = Image.open(ROUND66_SHEETS / f"{stem}-main.webp").convert("RGB")
        extra_img = Image.open(ROUND66_SHEETS / f"{stem}-extra.webp").convert("RGB")
        mx0, my0 = detect_grid_origin(main_img)
        ex0, ey0 = detect_grid_origin(extra_img)

        for r, tid in enumerate(ids):
            num = f"{tid:03d}"
            # Main 6 pages: 01..06
            for c, (code, label) in enumerate(MAIN_PAGE_LABELS):
                x = mx0 + c * COL_PITCH
                y = my0 + r * ROW_PITCH
                crop = main_img.crop((x, y, x + CELL, y + CELL))
                out_rel = f"assets/detail/{num}-{code}.jpg"
                crop.save(OUT / out_rel, format="JPEG", quality=88, optimize=True)
                result[tid].append((out_rel, label, True))
            # Extra 3 pages: 00, 07, 08
            for c, (code, label) in enumerate(EXTRA_PAGE_LABELS):
                x = ex0 + c * COL_PITCH
                y = ey0 + r * ROW_PITCH
                crop = extra_img.crop((x, y, x + CELL, y + CELL))
                out_rel = f"assets/detail/{num}-{code}.jpg"
                crop.save(OUT / out_rel, format="JPEG", quality=88, optimize=True)
                result[tid].append((out_rel, label, True))

    return result


def collect_themes() -> list[dict]:
    free_names = load_free_names()
    themes = []
    for tid in range(1, 109):
        cat = category_of(tid)
        r66_dir = ROUND66 / str(tid)
        if r66_dir.is_dir() and (r66_dir / "theme.json").is_file():
            meta = json.loads((r66_dir / "theme.json").read_text(encoding="utf-8"))
            name = meta["name"]
            pages = 5 if tid in FIVE_PAGE else 8
            status = "已上板实测" if tid in FIVE_PAGE else "LVGL 模拟器验证（外置 NOR）"
            source = "round66"
        else:
            name = free_names.get(tid, f"主题 {tid:03d}")
            pages = 7
            status = "自由布局设计稿（浏览器预览）"
            source = "free_dials"
        themes.append({
            "id": tid,
            "num": f"{tid:03d}",
            "name": name,
            "cat": cat,
            "cat_label": CAT_LABELS[cat],
            "pages": pages,
            "status": status,
            "source": source,
            "has_nor": source == "round66",
        })
    return themes


COMMON_CSS = """
:root {
  --bg: #0b1020; --bg-soft: #10172e; --card: #141d38; --border: #24325b;
  --text: #e8eefc; --muted: #98a6cc; --gold: #f5c85b; --blue: #58a6ff;
  --green: #3fb950; --red: #ff7b72; --purple: #d2a8ff;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
html { scroll-behavior: smooth; }
body {
  font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", "PingFang SC", "Microsoft YaHei", sans-serif;
  background: radial-gradient(circle at 18% 0%, #1a2752 0%, var(--bg) 48%);
  color: var(--text); line-height: 1.65;
}
a { color: var(--blue); text-decoration: none; }
a:hover { text-decoration: underline; }
code {
  background: rgba(255,255,255,0.08); padding: 1px 6px; border-radius: 5px;
  font-family: ui-monospace, SFMono-Regular, Consolas, monospace; font-size: 0.9em; color: var(--gold);
}
.wrap { max-width: 1120px; margin: 0 auto; padding: 24px 20px 72px; }
header {
  position: sticky; top: 0; z-index: 20;
  background: rgba(11, 16, 32, 0.88); backdrop-filter: blur(12px);
  display: flex; align-items: center; justify-content: space-between;
  flex-wrap: wrap; gap: 12px; padding: 14px 0;
  border-bottom: 1px solid var(--border); margin-bottom: 32px;
}
.brand { font-size: 17px; font-weight: 700; color: var(--gold); }
nav { display: flex; gap: 16px; flex-wrap: wrap; font-size: 13.5px; }
nav a { color: var(--muted); }
nav a:hover { color: var(--text); text-decoration: none; }
.badge {
  display: inline-block; font-size: 12px; color: var(--gold);
  background: rgba(245, 200, 91, 0.12); border: 1px solid rgba(245, 200, 91, 0.35);
  border-radius: 999px; padding: 3px 12px; margin-bottom: 12px;
}
.btn {
  display: inline-block; padding: 9px 16px; border-radius: 10px;
  font-weight: 600; font-size: 13.5px; transition: opacity .15s;
}
.btn:hover { opacity: 0.9; text-decoration: none; }
.btn-primary { background: var(--gold); color: #0b1020; }
.btn-ghost { background: var(--card); color: var(--text); border: 1px solid var(--border); }
.card {
  background: var(--card); border: 1px solid var(--border);
  border-radius: 14px; padding: 18px;
}
.card h3 { font-size: 15.5px; margin-bottom: 6px; color: var(--text); }
.card p, .card li { font-size: 13.5px; color: var(--muted); }
.card ul { padding-left: 18px; margin-top: 6px; }
.card li { margin-bottom: 4px; }
.grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(240px, 1fr)); gap: 14px; }
.grid-2 { display: grid; grid-template-columns: repeat(auto-fit, minmax(320px, 1fr)); gap: 14px; }
.pages-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(240px, 1fr)); gap: 16px; }
.issue-tag { display: inline-block; font-size: 11px; padding: 2px 8px; border-radius: 999px; margin-bottom: 8px; font-weight: 600; }
.tag-hw { background: rgba(255,123,114,0.14); color: var(--red); border: 1px solid rgba(255,123,114,0.35); }
.tag-perf { background: rgba(245,200,91,0.14); color: var(--gold); border: 1px solid rgba(245,200,91,0.35); }
.tag-ota { background: rgba(88,166,255,0.14); color: var(--blue); border: 1px solid rgba(88,166,255,0.35); }
.tag-ui { background: rgba(210,168,255,0.14); color: var(--purple); border: 1px solid rgba(210,168,255,0.35); }
table { width: 100%; border-collapse: collapse; font-size: 13px; background: var(--card); border: 1px solid var(--border); border-radius: 12px; overflow: hidden; }
th, td { padding: 10px 12px; text-align: left; border-bottom: 1px solid var(--border); }
th { background: #192447; color: var(--gold); font-weight: 600; }
tr:last-child td { border-bottom: none; }
footer {
  margin-top: 60px; padding-top: 18px; border-top: 1px solid var(--border);
  font-size: 13px; color: var(--muted); display: flex; justify-content: space-between; flex-wrap: wrap; gap: 10px;
}
.status-dot { display: inline-block; width: 8px; height: 8px; border-radius: 50%; background: var(--green); margin-right: 6px; vertical-align: middle; }
"""


def write_subpage(t: dict, prev_t: dict, next_t: dict, hero_img: str, extra_assets: list[tuple[str, str, bool]]) -> None:
    tid = t["id"]
    num = t["num"]
    name_e = html.escape(t["name"])
    cat_e = html.escape(t["cat_label"])
    status_e = html.escape(t["status"])

    asset_html = []
    for rel_src, label, is_round in extra_assets:
        rad = "50%" if is_round else "12px"
        asset_html.append(
            f'<div class="card" style="text-align:center;">'
            f'<img loading="lazy" src="../{rel_src}" alt="{html.escape(label)}" style="width:100%;max-width:300px;border-radius:{rad};display:block;margin:0 auto 10px;background:#0b1020;">'
            f'<div style="font-size:13px;color:var(--muted);">{html.escape(label)}</div></div>'
        )
    gallery_block = "\n".join(asset_html)

    if t["has_nor"]:
        build_block = f"""
        <div class="card" style="margin-top:24px;">
          <h3>构建此主题（PCB1_2 外置 NOR · 公开离线版）</h3>
          <p style="margin-top:6px;">
            <code>BK7258_REQUIRE_RUST=0 BK7258_PROTOCOL_DIR="" python3 code/scripts/theme_catalog.py build {tid}</code>
          </p>
        </div>"""
    else:
        build_block = f"""
        <div class="card" style="margin-top:24px;">
          <h3>完整 7 页交互预览说明</h3>
          <p>主题 #{num}「{name_e}」的完整 7 页（行车仪表、电芯电压、保护板连接、控制器连接、温度与故障、显示设置、驻车姿态）交互版保存在仓库
          <a href="https://github.com/ndsl95/BK7258/blob/main/doc/bk7258-free-dials-20261214/README.md" target="_blank">doc/bk7258-free-dials-20261214/</a>，下载后可用浏览器直接切换查看。</p>
        </div>"""

    page_html = f"""<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>#{num} {name_e} · BK7258 主题详情</title>
  <style>{COMMON_CSS}
    .hero {{ display:grid; grid-template-columns: 360px 1fr; gap:32px; align-items:center; margin-bottom:36px; }}
    @media (max-width: 780px) {{ .hero {{ grid-template-columns:1fr; text-align:center; }} }}
    .hero img {{ width:100%; max-width:340px; border-radius:50%; display:block; margin:0 auto; box-shadow:0 20px 52px rgba(0,0,0,.5); }}
    .pager {{ display:flex; justify-content:space-between; gap:12px; flex-wrap:wrap; margin-top:32px; }}
  </style>
</head>
<body>
  <div class="wrap">
    <header>
      <a class="brand" href="../index.html#themes" style="text-decoration:none;">← 返回 108 套主题图鉴</a>
      <nav>
        <a href="../index.html">首页</a>
        <a href="../index.html#pitfalls">踩坑实录</a>
        <a href="../index.html#skills">Skill 心得</a>
        <a href="https://github.com/ndsl95/BK7258" target="_blank">GitHub</a>
      </nav>
    </header>

    <div class="hero">
      <div><img src="../{hero_img}" alt="{name_e}"></div>
      <div>
        <div class="badge">#{num} · {cat_e}</div>
        <h1 style="font-size:36px;margin-bottom:12px;">{name_e}</h1>
        <p style="color:var(--muted);margin-bottom:18px;">
          {status_e} · 导航页数：<strong>{t["pages"]} 页</strong> · 本页包含 <strong>{len(extra_assets)}</strong> 张画面切片
        </p>
        <table style="max-width:460px;">
          <tr><th>主题编号</th><td><code>#{num}</code></td></tr>
          <tr><th>主题名称</th><td>{name_e}</td></tr>
          <tr><th>分类</th><td>{cat_e}</td></tr>
          <tr><th>页面结构</th><td>{t["pages"]} 页滚轮/触摸循环</td></tr>
          <tr><th>当前状态</th><td>{status_e}</td></tr>
        </table>
      </div>
    </div>

    <h2 style="font-size:22px;margin-bottom:16px;">全部页面切片预览</h2>
    <div class="pages-grid">
      {gallery_block}
    </div>

    {build_block}

    <div class="pager">
      <a class="btn btn-ghost" href="{prev_t['num']}.html">← #{prev_t['num']} {html.escape(prev_t['name'])}</a>
      <a class="btn btn-primary" href="../index.html#themes">全部 108 套主题</a>
      <a class="btn btn-ghost" href="{next_t['num']}.html">#{next_t['num']} {html.escape(next_t['name'])} →</a>
    </div>

    <footer>
      <span>© ndsl95 · BK7258 电摩圆屏仪表 · 主题 #{num}</span>
      <span><a href="https://github.com/ndsl95/BK7258/actions/workflows/bk7258.yml"><span class="status-dot"></span>bk7258 CI</a></span>
    </footer>
  </div>
</body>
</html>
"""
    (OUT / "themes" / f"{num}.html").write_text(page_html, encoding="utf-8")


def build_index(themes: list[dict]) -> None:
    counts = {k: sum(1 for t in themes if t["cat"] == k) for k in CAT_LABELS}
    cards_json = json.dumps([
        [t["id"], t["num"], t["name"], t["pages"], t["cat"], t["thumb"]]
        for t in themes
    ], ensure_ascii=False)

    index_html = f"""<!doctype html>
<html lang="zh-CN">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>BK7258 快拆式电摩圆屏仪表 · 108 套主题图鉴与工程复盘</title>
  <style>{COMMON_CSS}
    .hero {{ display:grid; grid-template-columns:1.1fr 0.9fr; gap:36px; align-items:center; margin-bottom:48px; }}
    @media (max-width:820px) {{ .hero {{ grid-template-columns:1fr; text-align:center; }} }}
    h1 {{ font-size:38px; line-height:1.2; margin-bottom:14px; }}
    h2 {{ font-size:24px; margin-bottom:10px; }}
    .sec-desc {{ color:var(--muted); font-size:14px; margin-bottom:20px; }}
    section {{ margin-top:56px; scroll-margin-top:76px; }}
    .lead {{ color:var(--muted); font-size:15.5px; margin-bottom:22px; }}
    .metrics {{ display:grid; grid-template-columns:repeat(3,1fr); gap:12px; margin-bottom:24px; }}
    .metric {{ background:var(--card); border:1px solid var(--border); border-radius:12px; padding:12px 10px; text-align:center; }}
    .metric strong {{ display:block; font-size:20px; color:var(--gold); }}
    .metric span {{ font-size:12px; color:var(--muted); }}
    .actions {{ display:flex; gap:10px; flex-wrap:wrap; }}
    @media (max-width:820px) {{ .actions {{ justify-content:center; }} }}
    .hero-media {{ background:var(--bg-soft); border:1px solid var(--border); border-radius:22px; padding:18px; text-align:center; box-shadow:0 18px 48px rgba(0,0,0,.45); }}
    .hero-media img {{ width:100%; max-width:360px; border-radius:50%; display:block; margin:0 auto 10px; }}
    .caption {{ font-size:12px; color:var(--muted); }}
    .bar-row {{ display:grid; grid-template-columns:150px 1fr 64px; gap:12px; align-items:center; margin-bottom:10px; font-size:13px; }}
    .bar-track {{ background:#0f162b; border-radius:999px; height:12px; overflow:hidden; border:1px solid var(--border); }}
    .bar-fill {{ height:100%; background:linear-gradient(90deg,var(--blue),var(--gold)); border-radius:999px; }}
    .note {{ background:rgba(88,166,255,.08); border:1px solid rgba(88,166,255,.28); border-radius:12px; padding:14px 18px; font-size:13px; color:var(--muted); margin-top:18px; }}
    .filter-bar {{ display:flex; flex-wrap:wrap; gap:8px; align-items:center; margin-bottom:18px; }}
    .filter-btn {{ background:var(--card); color:var(--muted); border:1px solid var(--border); padding:6px 14px; border-radius:999px; font-size:13px; cursor:pointer; }}
    .filter-btn.active, .filter-btn:hover {{ background:var(--gold); color:#0b1020; border-color:var(--gold); font-weight:600; }}
    .search-input {{ margin-left:auto; background:var(--bg-soft); border:1px solid var(--border); color:var(--text); padding:6px 12px; border-radius:999px; font-size:13px; min-width:190px; outline:none; }}
    .search-input:focus {{ border-color:var(--gold); }}
    .theme-grid {{ display:grid; grid-template-columns:repeat(auto-fill,minmax(150px,1fr)); gap:14px; }}
    .theme-card {{ display:block; background:var(--card); border:1px solid var(--border); border-radius:14px; padding:10px; text-align:center; color:inherit; transition:transform .15s,border-color .15s; }}
    .theme-card:hover {{ transform:translateY(-2px); border-color:var(--gold); text-decoration:none; }}
    .theme-card img {{ width:100%; aspect-ratio:1/1; object-fit:cover; border-radius:50%; display:block; margin-bottom:8px; background:#0b1020; }}
    .theme-name {{ font-size:13px; font-weight:600; color:var(--text); }}
    .theme-meta {{ font-size:11px; color:var(--muted); }}
  </style>
</head>
<body>
  <div class="wrap">
    <header>
      <div class="brand">BK7258 · 电摩圆屏仪表</div>
      <nav>
        <a href="#hardware">硬件与选型</a>
        <a href="#pitfalls">踩坑与排障</a>
        <a href="#perf">性能调优</a>
        <a href="#skills">Skill 心得</a>
        <a href="#themes">108 套主题图鉴</a>
        <a href="#videos">视频与 3D</a>
        <a href="https://github.com/ndsl95/BK7258/actions">Actions CI</a>
      </nav>
    </header>

    <div class="hero">
      <div>
        <div class="badge">嘉立创开源 CERN-OHL-W-2.0 · 复刻成本约 ¥150 · 108 套独立主题页</div>
        <h1>BK7258 快拆式电摩圆屏仪表</h1>
        <p class="lead">
          直径 46.4 mm 四层圆板 + 1.8 英寸 360×360 QSPI 电容触摸圆屏。单侧拨滚轮完成五页循环与设置；停车快拆带走。
          完整记录硬件踩坑、60 FPS 双核优化与 5 套可复用 AI Skill 经验。
        </p>
        <div class="metrics">
          <div class="metric"><strong>60.00</strong><span>前景发屏 FPS</span></div>
          <div class="metric"><strong>59.97</strong><span>背景交接 FPS</span></div>
          <div class="metric"><strong>108</strong><span>主题独立子页面</span></div>
        </div>
        <div class="actions">
          <a class="btn btn-primary" href="https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-r2-pcb1-2/StarryNight-Scene21-WiFi-OTA-v5-R2-Public.bin">下载 v5 R2 手机 OTA</a>
          <a class="btn btn-ghost" href="https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-r2-pcb1-2/BK7258-PCB1_2-Basic-v5-R2-Public.zip">初装 ZIP</a>
          <a class="btn btn-ghost" href="https://oshwhub.com/ndsl95/project_cmbezcyc" target="_blank">立创开源工程</a>
          <a class="btn btn-ghost" href="https://github.com/ndsl95/BK7258" target="_blank">GitHub 源码</a>
        </div>
        <div class="note">
          公开版固件仅保留设备界面，不含蚂蚁保护板 / 远驱控制器私有通信协议；星月夜 R2 需 <strong>16 MiB U2</strong>，早期 8 MiB 样板请勿直接刷入。
        </div>
      </div>
      <div class="hero-media">
        <a href="themes/001.html"><img src="assets/scene21-2x.webp" alt="星月夜 Scene21 主仪表动图"></a>
        <div class="caption">星月夜 Scene21 · 点击进入 #001 详情页</div>
      </div>
    </div>

    <section id="hardware">
      <h2>硬件选型与核心架构</h2>
      <p class="sec-desc">RevC_JLC (PCB1_2) 四层圆板核心器件与选型原因。</p>
      <div class="grid" style="margin-bottom:18px;">
        <div class="card"><h3>为什么做独立仪表</h3><p>12 寸前轮短行程电摩车把震动明显，手机 K80 Pro 主摄曾出现持续抖动无法对焦；底部 1/4″-20 螺纹快拆，避免 OIS 受损并防盗。</p></div>
        <div class="card"><h3>为什么选 BK7258</h3><p>ESP32-S3 原型在复杂界面下难稳 60 FPS；BK7258 模组面积小、双核 AP + Wi-Fi/BLE 集成度高，给圆板走线留足空间。</p></div>
        <div class="card"><h3>PSRAM 与显示池</h3><p>16 MiB PSRAM 布局将显示缓冲池从 5,568 KiB 扩至 <strong>11,712 KiB</strong>，打开全部 8 页后仍余约 6.80 MiB，默认运行在 160 MHz。</p></div>
      </div>
      <div style="overflow-x:auto;">
        <table>
          <thead><tr><th>位号 / 功能</th><th>型号 / 规格</th><th>立创编号</th><th>说明</th></tr></thead>
          <tbody>
            <tr><td>U1 主控</td><td>LC-OPEN-BK7258-MOD</td><td>C55863540</td><td>嘉立创模组，实板验证 16 MiB PSRAM</td></tr>
            <tr><td>圆屏总成</td><td>W180TE010I-18Z(CTP-A1)</td><td>整套采购</td><td>乐康 1.8″ 360×360，ST77916 (QSPI1) + CST816D (I²C)</td></tr>
            <tr><td>J5 排线座</td><td>FH12A-18S-0.5SH(55)</td><td>C597997</td><td>18P 0.5 mm 上接触式，注意折回朝向</td></tr>
            <tr><td>SW1 侧拨滚轮</td><td>SIQ-02FVS3</td><td>C29780879</td><td>A/B 相接 P19/P18，按压 P43（低电平有效）</td></tr>
            <tr><td>U2 外置 Flash</td><td>W25Q128JVSIQ / W25Q64</td><td>C113767 / C2943203</td><td>星月夜 R2 需 16 MiB；实板曾焊到 8 MiB（EF 40 17）</td></tr>
            <tr><td>U8 / U9 / U10</td><td>SC7A20TR / VEML7700-TR / FT24C16A</td><td>C5126709 / C504893 / C232876</td><td>共用 I²C：驻车倾角、自动背光、偏好双槽存储</td></tr>
          </tbody>
        </table>
      </div>
    </section>

    <section id="pitfalls">
      <h2>踩坑与排障实录</h2>
      <p class="sec-desc">从打板焊接、驱动适配到双核渲染和 OTA 升级，实际踩过并解决的关键问题。</p>
      <div class="grid-2">
        <div class="card"><span class="issue-tag tag-hw">硬件 · I²C</span><h3>EEPROM 校验失败 → U9 光感焊反</h3><p>触摸、U8、U9、U10 共用 I²C。逐个隔离排查：拆掉 U8 故障仍在，拆掉 U9 后总线立即恢复，复核确认 <strong>VEML7700-TR 侧视型光感装反</strong>。重焊后全部通过。</p></div>
        <div class="card"><span class="issue-tag tag-hw">硬件 · Flash / FPC</span><h3>U2 容量不符与 J5 排线挤压</h3><p>BOM 为 16 MiB W25Q128，但样板读出 JEDEC ID 为 <code>EF 40 17</code>（8 MiB W25Q64）。J5 为上接触式且排线受挤压，下版拟上移 3～4 mm，并把 U2 改 QSPI0。</p></div>
        <div class="card"><span class="issue-tag tag-perf">渲染 · 边缘与残影</span><h3>两个边缘问题，两个不同原因</h3><ul><li><strong>IMU 页留黑边</strong>：175 px 留了 5 px 静止圈，改为 182 px 过扫描并裁到 360 列。</li><li><strong>指针旁一圈不动</strong>：整圈禁运改为按真实 SVG 刻度、弧线与文字生成精确遮罩。</li></ul></div>
        <div class="card"><span class="issue-tag tag-perf">渲染 · 月亮跳变</span><h3>满幅旋转流畅，低速变速却跳</h3><p>四档底图曾把月亮直径写死在档位里。拆出干净底片 + 独立预乘透明度精灵，用定点双线性连续缩放，与天空档号滞回彻底解耦。</p></div>
        <div class="card"><span class="issue-tag tag-ota">OTA · 扇区与回退</span><h3>2 MiB 下载区装 10.85 MiB 升级包</h3><p>压缩程序（1.5 MB）暂存 <code>0x2FD000–0x4FCFFF</code>，其余直写对应分区，回读校验通过后再 Commit。R2 增加 6.5 MHz 复读确认防误擦；失败自动回退黑白主题。</p></div>
        <div class="card"><span class="issue-tag tag-hw">背光 · AI 协作</span><h3>背光不变化 + AI 辅助 PCB 四步法</h3><p>修复亮度百分比变了屏幕不动的问题，新增 240 ms 渐变与五档灵敏度。PCB 拆成「原理图 → 功能分组 → 人工布线 → AI 核对网络表」四步最可靠。</p></div>
      </div>
    </section>

    <section id="perf">
      <h2>《星月夜》性能调优路线</h2>
      <p class="sec-desc">最早全效果实时绘制仅 <strong>10.97 FPS</strong>；先减少无谓工作（离线烘焙 TAP1），再优化由谁执行（双核分工 + 圆屏五段裁切）。</p>
      <div class="grid-2">
        <div class="card">
          <h3>背景 FPS 逐轮实测</h3>
          <div style="margin-top:14px;">
            <div class="bar-row"><span>原版双核</span><div class="bar-track"><div class="bar-fill" style="width:64.5%"></div></div><strong>38.68</strong></div>
            <div class="bar-row"><span>PSRAM 120→160MHz</span><div class="bar-track"><div class="bar-fill" style="width:75.0%"></div></div><strong>45.01</strong></div>
            <div class="bar-row"><span>提高背景上限</span><div class="bar-track"><div class="bar-fill" style="width:85.9%"></div></div><strong>51.55</strong></div>
            <div class="bar-row"><span>同步复制</span><div class="bar-track"><div class="bar-fill" style="width:97.8%"></div></div><strong>58.70</strong></div>
            <div class="bar-row"><span>圆屏五段裁切</span><div class="bar-track"><div class="bar-fill" style="width:99.2%"></div></div><strong style="color:var(--gold)">59.50</strong></div>
          </div>
        </div>
        <div class="card">
          <h3>Rust 低栈双协议 & 三项渲染优化</h3>
          <table style="margin-top:10px;border:none;">
            <thead><tr><th>指标</th><th>原版</th><th>优化版</th></tr></thead>
            <tbody>
              <tr><td>协议解析平均耗时</td><td>288.90 μs</td><td><strong style="color:var(--gold)">71.23 μs（4.06×）</strong></td></tr>
              <tr><td>任务栈峰值</td><td>688 B</td><td>584 B</td></tr>
              <tr><td>AP1 / AP0 占用</td><td>92.48% / 60.93%</td><td>91.28% / 62.50%</td></tr>
              <tr><td>后台渲染超预算占比</td><td>30.05%</td><td><strong style="color:var(--green)">17.00%</strong></td></tr>
              <tr><td>AP Flash 增量</td><td>—</td><td>仅 +88 B</td></tr>
            </tbody>
          </table>
        </div>
      </div>
    </section>

    <section id="skills">
      <h2>5 套 AI Skill 心得沉淀</h2>
      <p class="sec-desc">把踩坑经验沉淀成仓库内可直接复用的 Skill 文档（<code>doc/skills/</code>）。</p>
      <div class="grid">
        <div class="card"><span class="issue-tag tag-ui">round-dashboard-ui</span><h3>圆屏仪表 UI 设计</h3><ul><li>让原画留白决定布局</li><li>每个主题设计专属轮廓指针</li><li>连续/阈值动效分离</li><li>五页循环 + 0.7s 长按回首页</li></ul><p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/doc/skills/round-dashboard-ui/SKILL.md" target="_blank">SKILL.md →</a></p></div>
        <div class="card"><span class="issue-tag tag-perf">bk7258-render-engine</span><h3>双核图形渲染引擎</h3><ul><li>明确缓冲写入者/读者/覆盖时机</li><li>先消无效写入，再加缓存</li><li>按物理缓冲保存静态态</li><li>扫全相位查天空/精灵跳变</li></ul><p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/doc/skills/bk7258-render-engine/SKILL.md" target="_blank">SKILL.md →</a></p></div>
        <div class="card"><span class="issue-tag tag-ota">dashboard-theme-compiler</span><h3>主题预渲染编译器</h3><ul><li>只从不可变原图采样</li><li>变尺寸元素拆底片 + 精灵</li><li>真实几何轮廓遮罩</li><li>拆分空间/时间/档位误差</li></ul><p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/doc/skills/dashboard-theme-compiler/SKILL.md" target="_blank">SKILL.md →</a></p></div>
        <div class="card"><span class="issue-tag tag-perf">bk7258-performance</span><h3>实测性能分析</h3><ul><li>区分 sent / bg / unique / blended</li><li>先算每圈带宽再定槽数</li><li>单变量 A/B 保留异常窗口</li><li>关注 p95/p99 长尾</li></ul><p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/doc/skills/bk7258-performance/SKILL.md" target="_blank">SKILL.md →</a></p></div>
        <div class="card"><span class="issue-tag tag-hw">bk7258-firmware-architecture</span><h3>固件架构与交付</h3><ul><li>数据/主题/引擎/平台严格解耦</li><li>干净工作树复现构建</li><li>公开离线与私有 Rust 双轨隔离</li><li>七态交付口径</li></ul><p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/doc/skills/bk7258-firmware-architecture/SKILL.md" target="_blank">SKILL.md →</a></p></div>
      </div>
    </section>

    <section id="themes">
      <h2>全部 108 套主题图鉴</h2>
      <p class="sec-desc">全部缩略图均展示带<strong>车速数字、刻度与专属指针</strong>的完整主仪表画面；点击卡片进入独立详情页。</p>
      <div class="filter-bar">
        <button class="filter-btn active" data-cat="all">全部 (108)</button>
        <button class="filter-btn" data-cat="five">五页主推 ({counts['five']})</button>
        <button class="filter-btn" data-cat="art">名画与艺术 ({counts['art']})</button>
        <button class="filter-btn" data-cat="anime">经典动漫 ({counts['anime']})</button>
        <button class="filter-btn" data-cat="car">汽车品牌 ({counts['car']})</button>
        <button class="filter-btn" data-cat="moto">摩托品牌 ({counts['moto']})</button>
        <button class="filter-btn" data-cat="female">花卉/珠宝/萌系/国风 ({counts['female']})</button>
        <input class="search-input" id="themeSearch" type="search" placeholder="搜索编号或主题名…">
      </div>
      <div class="theme-grid" id="themeGrid"></div>
    </section>

    <section id="videos">
      <h2>实拍与演示视频</h2>
      <p class="sec-desc">已从立创开源工程完整同步 3 段实拍/模拟演示视频（<code>doc/showcase/videos/</code>）及外壳装配动画。</p>
      <div class="grid-2">
        <div class="card">
          <h3>《星月夜》实板演示</h3>
          <video controls preload="metadata" style="width:100%;border-radius:10px;margin-top:8px;background:#000;">
            <source src="assets/videos/03-starry-night-live.mp4" type="video/mp4">
          </video>
        </div>
        <div class="card">
          <h3>圆屏硬件实拍测试</h3>
          <video controls preload="metadata" style="width:100%;border-radius:10px;margin-top:8px;background:#000;">
            <source src="assets/videos/02-hardware-demo.mp4" type="video/mp4">
          </video>
        </div>
        <div class="card">
          <h3>主板三页模拟演示（实机配色版）</h3>
          <video controls preload="metadata" style="width:100%;border-radius:10px;margin-top:8px;background:#000;">
            <source src="assets/videos/01-ui-sim-3pages.mp4" type="video/mp4">
          </video>
        </div>
        <div class="card">
          <h3>快拆外壳装配动画</h3>
          <video controls preload="metadata" style="width:100%;border-radius:10px;margin-top:8px;background:#000;">
            <source src="assets/videos/assembly.mp4" type="video/mp4">
          </video>
        </div>
      </div>
    </section>

    <section id="enclosure">
      <h2>3D 外壳模型 & 装配动画</h2>
      <p class="sec-desc">RevC 快拆外壳（底部 1/4″-20 螺纹）全部 STEP / STL / Blender 源文件均已开源在仓库 <code>外壳/</code> 目录。</p>
      <div class="grid">
        <div class="card">
          <h3>完整装配体（STEP）</h3>
          <p>含 PCB 与圆屏的完整结构装配模型（2.19 MB）。</p>
          <p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/%E5%A4%96%E5%A3%B3/BK7258_Motorcycle_Enclosure_RevC/00_full_assembly_with_pcb_lcd.step" target="_blank">00_full_assembly_with_pcb_lcd.step →</a></p>
        </div>
        <div class="card">
          <h3>前圈 / 中框 / 后盖（STL & STEP）</h3>
          <p>可直接切片 3D 打印的三件套结构件 + Blender 预览文件。</p>
          <p style="margin-top:8px;">
            <a href="https://github.com/ndsl95/BK7258/tree/main/%E5%A4%96%E5%A3%B3/BK7258_Motorcycle_Enclosure_RevC" target="_blank">浏览全部 3D 文件 →</a>
          </p>
        </div>
        <div class="card">
          <h3>参数化生成脚本</h3>
          <p>用于修改开口尺寸、配合公差并重新导出全部模型。</p>
          <p style="margin-top:8px;"><a href="https://github.com/ndsl95/BK7258/blob/main/%E5%A4%96%E5%A3%B3/bk7258_enclosure.py" target="_blank">bk7258_enclosure.py →</a></p>
        </div>
      </div>
    </section>

    <footer>
      <span>© ndsl95 · BK7258 电摩圆屏仪表 · <a href="https://github.com/ndsl95/BK7258/actions/workflows/bk7258.yml"><span class="status-dot"></span>bk7258 CI</a></span>
      <span>由 GitHub Actions 自动切片生成 108 个主题子页面并部署</span>
    </footer>
  </div>

  <script>
    const THEMES = {cards_json};
    let currentCat = "all";
    const grid = document.getElementById("themeGrid");
    const search = document.getElementById("themeSearch");
    function render() {{
      const q = search.value.trim().toLowerCase();
      grid.innerHTML = "";
      for (const [id, num, name, pages, cat, thumb] of THEMES) {{
        if (currentCat !== "all" && cat !== currentCat) continue;
        if (q && !name.toLowerCase().includes(q) && !num.includes(q) && !String(id).includes(q)) continue;
        const a = document.createElement("a");
        a.className = "theme-card";
        a.href = `themes/${{num}}.html`;
        a.innerHTML = `<img loading="lazy" src="${{thumb}}" alt="${{name}}"><div class="theme-name">${{name}}</div><div class="theme-meta">#${{num}} · ${{pages}} 页</div>`;
        grid.appendChild(a);
      }}
    }}
    document.querySelectorAll(".filter-btn").forEach(btn => {{
      btn.onclick = () => {{
        document.querySelectorAll(".filter-btn").forEach(b => b.classList.remove("active"));
        btn.classList.add("active");
        currentCat = btn.dataset.cat;
        render();
      }};
    }});
    search.oninput = render;
    render();
  </script>
</body>
</html>
"""
    (OUT / "index.html").write_text(index_html, encoding="utf-8")


def main() -> None:
    if OUT.exists():
        # Preserve pre-rendered assets/detail/free-dials-* if render_free_dials.py ran before build.py
        keep_dir = ROOT / "_free_dials_cache"
        if (OUT / "assets/detail/free-dials-manifest.json").is_file():
            if keep_dir.exists():
                shutil.rmtree(keep_dir)
            shutil.copytree(OUT / "assets/detail", keep_dir)
        shutil.rmtree(OUT)
    else:
        keep_dir = ROOT / "_free_dials_cache"
    (OUT / "assets/themes").mkdir(parents=True, exist_ok=True)
    (OUT / "assets/detail").mkdir(parents=True, exist_ok=True)
    (OUT / "themes").mkdir(parents=True, exist_ok=True)
    if keep_dir.is_dir():
        for fp in keep_dir.iterdir():
            shutil.copy2(fp, OUT / "assets/detail" / fp.name)
        shutil.rmtree(keep_dir)

    # Hero animation
    shutil.copy2(ROOT / "doc/starry-five/firmware/scene21-2x.webp", OUT / "assets/scene21-2x.webp")

    # Videos (3 synced from OSHWHub + assembly animation)
    vid_out = OUT / "assets/videos"
    vid_out.mkdir(parents=True, exist_ok=True)
    for vf in (ROOT / "doc/showcase/videos").glob("*.mp4"):
        shutil.copy2(vf, vid_out / vf.name)
    asm_mp4 = ROOT / "doc/showcase/animations/assembly.mp4"
    if asm_mp4.is_file():
        shutil.copy2(asm_mp4, vid_out / "assembly.mp4")

    # Slice exact 360x360 circular home dashboards from overview.jpg for themes 002..042
    overview_img = Image.open(FREE_DIALS_OVERVIEW).convert("RGB")
    free_index = {tid: idx for idx, tid in enumerate(FREE_DIALS_IDS)}

    # Slice all 9 inner pages for themes 43..108 from round66 sheets
    round66_pages = slice_round66_sheets()

    # Optional pre-rendered 7-page manifest for free-dials themes (generated by render_free_dials.py)
    free_manifest_path = OUT / "assets/detail/free-dials-manifest.json"
    free_manifest: dict[str, list[dict]] = {}
    if free_manifest_path.is_file():
        free_manifest = json.loads(free_manifest_path.read_text(encoding="utf-8"))

    themes = collect_themes()
    assert len(themes) == 108, f"Expected 108 themes, got {len(themes)}"

    for i, t in enumerate(themes):
        tid = t["id"]
        num = t["num"]
        extra_assets: list[tuple[str, str, bool]] = []

        if tid in FIVE_PAGE:
            src_dir = ROUND66 / str(tid)
            shutil.copy2(src_dir / "home.png", OUT / f"assets/themes/{num}.png")
            hero_img = f"assets/themes/{num}.png"
            for rel_path, label, is_round in FEATURED_EXTRA[tid]:
                fp = ROOT / rel_path
                if fp.is_file():
                    out_name = f"{num}-feat-{fp.name}"
                    shutil.copy2(fp, OUT / f"assets/detail/{out_name}")
                    extra_assets.append((f"assets/detail/{out_name}", label, is_round))
            if extra_assets:
                hero_img = extra_assets[0][0]
            # Use static pointer home screenshot for the gallery thumbnail
            t["thumb"] = extra_assets[1][0] if len(extra_assets) > 1 else hero_img
        elif t["source"] == "round66":
            src_dir = ROUND66 / str(tid)
            shutil.copy2(src_dir / "home.png", OUT / f"assets/themes/{num}.png")
            # Add all 9 sliced real pages!
            extra_assets.extend(round66_pages[tid])
            # Use p01 (complete home screen with speed digits & custom pointer!) as thumbnail and hero fallback
            p01_rel = round66_pages[tid][0][0]
            t["thumb"] = p01_rel
            hero_img = p01_rel
            # Also include animated home preview if available (shown in detail gallery)
            anim = ROUND66_HOME_ANIM / f"{tid}.webp"
            if anim.is_file():
                anim_out = f"assets/detail/{num}-anim.webp"
                shutil.copy2(anim, OUT / anim_out)
                extra_assets.insert(0, (anim_out, "动态首页预览", True))
                hero_img = anim_out
        else:
            idx = free_index[tid]
            x = 45 + (idx % 5) * 400
            y = 144 + (idx // 5) * 430
            crop = overview_img.crop((x, y, x + 360, y + 360))
            crop.save(OUT / f"assets/themes/{num}.png", format="PNG", optimize=True)
            hero_img = f"assets/themes/{num}.png"
            t["thumb"] = hero_img
            if str(tid) in free_manifest:
                for entry in free_manifest[str(tid)]:
                    extra_assets.append((entry["src"], entry["label"], True))
            else:
                extra_assets.append((hero_img, "首页主仪表预览（360×360 自由布局版）", True))

        write_subpage(t, themes[i - 1], themes[(i + 1) % 108], hero_img, extra_assets)

    build_index(themes)
    (OUT / ".nojekyll").touch()
    print(f"Built {len(themes)} themes and subpages into {OUT}")


if __name__ == "__main__":
    main()
