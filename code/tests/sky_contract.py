"""Reject damaged copies without writing to the installed assets."""
from pathlib import Path
import json
import sys
import os
import zlib

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/'code/tools/theme_compiler/smooth'))
from asset_contract import validate

assets = Path(os.environ.get('BK7258_SCENE_DIR',root/'build/themes/001-starry-night'))/'smooth'
sky = (assets/'smooth.bin').read_bytes()
planes = (assets/'planes.bin').read_bytes()
meta = json.loads((assets/'smooth.json').read_text())
layout, header = validate(sky, meta, planes)
assert layout == (assets/'layout.h').read_text()
assert header == (assets/'planes.h').read_text()
invalid = bytes([255, 255])+sky[2:]
cases = [
    (sky[:-1], meta, planes),
    (sky, dict(meta, crc=0), planes),
    (sky, dict(meta, offsets=meta['offsets'][::-1]), planes),
    (invalid, dict(meta, crc=zlib.crc32(invalid)), planes),
    (sky, meta, planes[:-1]),
    (sky, meta, bytes([255])*4+planes[4:]),
    (sky, meta, planes[:6]+bytes([0])+planes[7:]),
    (sky, meta, planes[:7]+bytes([127])+planes[8:]),
]
for i, case in enumerate(cases):
    try:
        validate(*case)
    except ValueError:
        continue
    raise AssertionError(f'accepted damaged asset {i}')
print(f'asset layout OK, rejected {len(cases)} corrupt copies')
