"""Check presentation-only signing and replay timing without a board or SDK."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageChops, ImageSequence

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "code/tools/theme_compiler"))
from preview_watermark import dial_layout, signed

capture = Image.new("RGBA", (360, 360), "#27394d")
capture.putpixel((0, 0), (0, 0, 0, 0))
original = capture.tobytes()
for layout in ("home", "starry", "landscape", "page", "photo"):
    first = signed(capture, layout)
    assert first.tobytes() == signed(capture, layout).tobytes()
    assert capture.tobytes() == original
    assert first.getchannel("A").tobytes() == capture.getchannel("A").tobytes()
    diff = ImageChops.difference(first.convert("RGB"), capture.convert("RGB"))
    x0, y0, x1, y1 = diff.getbbox()
    assert 130 <= x0 < x1 <= 230 and 270 <= y0 < y1 <= 340
assert [dial_layout(i) for i in (1, "32", 40, 109)] == ["starry", "landscape", "landscape", "home"]

with TemporaryDirectory() as tmp:
    folder = Path(tmp)
    # Real Scene21 encoder, synthetic RGB565 frames. No files in the gallery are overwritten.
    raw = folder / "hero.raw"
    with raw.open("wb") as stream:
        for i in range(96):
            stream.write((i * 601).to_bytes(2, "little") * (360 * 360))
    subprocess.run([sys.executable, "-B", str(ROOT / "doc/starry-five/firmware/frames.py"),
                    str(folder), "--scene21-hero"], check=True,
                   env=dict(os.environ, ROUND_PREVIEW_DIR=tmp))
    with Image.open(folder / "scene21-2x.webp") as anim:
        assert anim.n_frames == 96 and anim.info["loop"] == 0
        for frame in ImageSequence.Iterator(anim):
            rgba = frame.convert("RGBA")
            assert frame.info["duration"] == 22 and rgba.getpixel((0, 0))[3] == 0
            lo, hi = rgba.crop((142, 279, 218, 299)).convert("L").getextrema()
            assert hi - lo > 50
    print("PASS clean inputs, alpha, layout, 96 signed WebP frames")
    if shutil.which("node") and subprocess.run(
        ["node", "-e", "require('sharp')"], cwd=ROOT, stderr=subprocess.DEVNULL
    ).returncode == 0:
        import gzip
        with gzip.open(folder / "43.raw.gz", "wb") as source:
            source.write(raw.read_bytes()[:72 * 360 * 360 * 2])
        subprocess.run(["node", "doc/round66-motion/export.cjs", "43"], cwd=ROOT, check=True,
                       env=dict(os.environ, ROUND_FRAME_DIR=tmp, ROUND_APNG_DIR=tmp))
        with Image.open(folder / "43.png") as apng:
            assert apng.n_frames == 72 and apng.info["loop"] == 0
            for frame in ImageSequence.Iterator(apng):
                rgba = frame.convert("RGBA")
                assert round(frame.info["duration"] * 18) == 1000
                assert rgba.getpixel((0, 0))[3] == 0
                lo, hi = rgba.crop((142, 300, 218, 320)).convert("L").getextrema()
                assert hi - lo > 50
        print("PASS gallery APNG, 72 signed frames")
    else:
        print("SKIP gallery APNG (Node or sharp unavailable)")
    if shutil.which("ffmpeg"):
        dest = folder / "assembly.gif"
        subprocess.run([sys.executable, "-B", str(ROOT / "doc/showcase/export.py"),
                        str(ROOT / "doc/showcase/animations/assembly.mp4"), str(dest)], check=True)
        with Image.open(dest) as gif:
            assert gif.size == (480, 400) and gif.n_frames == 120 and gif.info["loop"] == 0
            assert sum(f.info["duration"] for f in ImageSequence.Iterator(gif)) == 10000
        print("PASS assembly GIF, 120 frames, 10 seconds")
    else:
        print("SKIP assembly GIF (FFmpeg unavailable)")
