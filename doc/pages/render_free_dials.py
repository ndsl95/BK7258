#!/usr/bin/env python3
"""Render all 7 pages for free-dials themes (002..031, 033..039, 041..042) via Playwright."""
import base64
import json
from pathlib import Path
from io import BytesIO

from PIL import Image
from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[2]
INDEX_HTML = ROOT / "doc/bk7258-free-dials-20261214/index.html"
OUT_DETAIL = ROOT / "_site/assets/detail"

FREE_DIALS_IDS = [i for i in range(2, 43) if i not in (32, 40)]

PAGE_SPECS = [
    (0, "p01", "行车仪表"),
    (1, "p02", "电芯电压"),
    (2, "p03", "保护板连接"),
    (3, "p04", "控制器连接"),
    (4, "p05", "温度与故障"),
    (5, "p06", "显示设置"),
    (6, "p05a", "驻车姿态"),
]


def main() -> None:
    OUT_DETAIL.mkdir(parents=True, exist_ok=True)
    url = INDEX_HTML.resolve().as_uri()
    manifest: dict[str, list[dict]] = {}

    with sync_playwright() as pw:
        browser = pw.chromium.launch(args=["--disable-accelerated-2d-canvas"])
        page = browser.new_page(viewport={"width": 1280, "height": 900})
        page.goto(url, wait_until="load")
        page.evaluate("async () => { if (window.ready) await window.ready; else if (window.init) await window.init(); }")
        # Wait briefly for web/embedded images & fonts
        page.wait_for_timeout(500)

        for tid in FREE_DIALS_IDS:
            num = f"{tid:03d}"
            frames = page.evaluate(
                """(id) => {
                    const canvas = document.createElement('canvas');
                    const out = document.createElement('canvas');
                    out.width = out.height = 360;
                    const g = out.getContext('2d');
                    g.imageSmoothingQuality = 'high';
                    const res = [];
                    for (let i = 0; i < 7; i++) {
                        draw(canvas, id, i);
                        g.clearRect(0, 0, 360, 360);
                        g.fillStyle = '#0b1020';
                        g.fillRect(0, 0, 360, 360);
                        g.drawImage(canvas, 0, 0, 360, 360);
                        res.push(out.toDataURL('image/png').split(',')[1]);
                    }
                    return res;
                }""",
                tid,
            )
            entries = []
            for idx, code, label in PAGE_SPECS:
                raw = base64.b64decode(frames[idx])
                img = Image.open(BytesIO(raw)).convert("RGB")
                rel = f"assets/detail/{num}-{code}.jpg"
                img.save(ROOT / "_site" / rel, format="JPEG", quality=88, optimize=True)
                entries.append({"src": rel, "label": label})
            manifest[str(tid)] = entries
            print(f"Rendered theme #{num} ({len(entries)} pages)")

        browser.close()

    (OUT_DETAIL / "free-dials-manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2),
        encoding="utf-8",
    )
    print(f"Done: rendered {len(manifest)} free-dials themes x 7 pages.")


if __name__ == "__main__":
    main()
