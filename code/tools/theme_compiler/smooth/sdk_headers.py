"""Validate the installed starry pair and export the SDK-only headers."""
from pathlib import Path
from hashlib import sha256
from asset_contract import validate, sprites
from sprite_spans import header as make_spans
import json
import sys
import os
import zlib

here=Path(__file__).resolve().parent
root=here.parents[3]
assets=Path(os.environ.get('BK7258_SCENE_DIR',root/'build/themes/001-starry-night'))
dest=Path(sys.argv[1]).resolve()
baseline=json.loads((here/'scene21.json').read_text())
for name,record in baseline.items():
    payload=(assets/name).read_bytes()
    if len(payload)!=record['size'] or sha256(payload).hexdigest()!=record['sha256']:
        raise ValueError('Mismatched Scene21 asset: '+name)
meta=json.loads((assets/'smooth/smooth.json').read_text())
planes=(assets/'smooth/planes.bin').read_bytes()
layout, header=validate((assets/'smooth/smooth.bin').read_bytes(),meta,planes)
for name,expected in [('planes.h',header),('layout.h',layout)]:
    if (assets/'smooth'/name).read_text()!=expected:
        raise ValueError('Stale layout: '+name)
(dest/'planes.h').write_text(header)
(dest/'layout.h').write_text(layout)
(dest/'sprite_spans.inc').write_text(make_spans((assets/'smooth/smooth.bin').read_bytes(),
    meta['offsets'], [2*r+1 for _,_,r in sprites()]))
blob=(assets/'animation.bin').read_bytes()
checks=[str(zlib.crc32(blob[pos:pos+2048]))+'u' for pos in range(0,len(blob),2048)]
(dest/'tap_crc.inc').write_text('static const uint32_t sums[]={'+','.join(checks)+'};\n')
