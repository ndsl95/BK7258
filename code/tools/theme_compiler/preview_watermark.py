"""Sign exported previews only. Inputs are always clean host captures."""
from functools import lru_cache
from pathlib import Path
from PIL import Image

LOGO = Path(__file__).with_name("ndsl95.png")


@lru_cache(maxsize=16)
def _logo(width):
    with Image.open(LOGO) as source:
        height = max(1, round(width * source.height / source.width))
        return source.resize((width, height), Image.Resampling.LANCZOS)


def signed(image, layout="home"):
    """Return a copy, leaving the capture, mask and device assets untouched."""
    y, width = {
        "home": (310, 74), "starry": (289, 74), "landscape": (286, 66),
        "page": (325, 65), "photo": (288, 84),
    }[layout]
    side = min(image.size)
    mark = _logo(max(1, round(side * width / 360)))
    result = image.convert("RGB")
    result.paste(mark, ((image.width - mark.width) // 2,
                        round(image.height * y / 360) - mark.height // 2), mark)
    if "A" in image.getbands() or "transparency" in image.info:
        result.putalpha(image.convert("RGBA").getchannel("A"))
    return result


def dial_layout(theme):
    if str(theme) == "1":
        return "starry"
    return "landscape" if str(theme) in ("32", "40") else "home"
