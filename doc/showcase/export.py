"""Export signed showcase images from original renders, never from the published GIF."""
import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "code/tools/theme_compiler"))
from preview_watermark import LOGO, signed


def assembly(source, output):
    filters = (
        "[0:v]fps=12,scale=480:400:flags=lanczos[base];"
        "[1:v]scale=92:-1[mark];[base][mark]overlay=(W-w)/2:320-h/2:format=rgb,"
        "split[a][b];[a]palettegen=stats_mode=diff:max_colors=160[p];"
        "[b][p]paletteuse=dither=bayer:bayer_scale=4:diff_mode=rectangle"
    )
    subprocess.run(["ffmpeg", "-nostdin", "-hide_banner", "-loglevel", "error", "-y",
                    "-i", str(source), "-i", str(LOGO), "-filter_complex_threads", "1",
                    "-filter_complex", filters, "-loop", "0", "-final_delay", "8", str(output)], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, nargs="?")
    parser.add_argument("output", type=Path, nargs="?")
    args = parser.parse_args()
    if args.source and not args.output:
        parser.error("Provide both source and output, or neither for the assembly GIF")
    src = args.source or HERE/"animations/assembly.mp4"
    dest = args.output or HERE/"animations/assembly.gif"
    if src.resolve() == dest.resolve() or (src.suffix.lower() == ".mp4") != (dest.suffix.lower() == ".gif"):
        parser.error("Use a separate destination for MP4 to GIF or still image to still image")
    dest.parent.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=dest.parent) as temp:
        path = Path(temp)/dest.name
        if src.suffix.lower() == ".mp4":
            assembly(src, path)
        else:
            with Image.open(src) as image:
                if getattr(image, "is_animated", False):
                    parser.error("Use the original animation exporter to retain all frames")
                signed(image, "photo").save(path, quality=95)
        path.replace(dest)


if __name__ == "__main__":
    main()
