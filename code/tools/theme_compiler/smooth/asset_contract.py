"""Shared host-side checks for theme 001. No image or SDK dependencies."""
from pathlib import Path
import re
import struct
import zlib

THEME = Path(__file__).resolve().parents[3]/'projects/wb5e_lvgl/ap/themes/001-starry-night'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sprites():
    rows = []
    for line in (THEME/'sprites.def').read_text().splitlines():
        if not line or line.startswith('//'):
            continue
        m = re.fullmatch(r'SPRITE\((\d+),(\d+),(\d+),(\d+)\)', line)
        require(m, 'sprite syntax')
        x, y, r, phase = map(int, m.groups())
        require(0 < r <= min(x, y, 359-x, 359-y) and phase < 144, 'sprite bounds')
        rows.append((x, y, r))
    require(rows, 'no sprites')
    return rows


def validate(sky, meta, planes):
    count = meta['count']
    require(count == 2201 and len(sky) == meta['size'], 'sky size')
    require(zlib.crc32(sky) == meta['crc'], 'sky CRC')
    cursor = (count*(34+2*196)+3)&~3
    offsets = []
    for _, _, r in sprites():
        offsets.append(cursor)
        cursor += (1024+73*(2*r+1)**2+3)&~3
    require(cursor == len(sky) and offsets == meta['offsets'], 'sky offsets')
    require(len(sky) <= 0x1c2000 and len(planes) <= 0xa0000, 'slot overflow')
    indices = struct.unpack_from(f'<{count}H', sky)
    require(len(set(indices)) == count and max(indices) < 15720, 'tile index')
    runs, samples = 2069, 16357
    require(len(planes) == runs*8+16*2*samples, 'plane size')
    for p, i, n, kind in struct.iter_unpack('<IHBB', planes[:runs*8]):
        require(n and p+n <= 360**2, 'plane destination')
        end=p+(n if kind>=32 else 360+2*n)
        require(not (p<216*360<end), 'parked sky boundary')
        if kind == 32:
            require(i+n <= samples, 'rim index')
        elif kind != 64:
            require(kind < 32 and kind & 15 and i+n <= 15720, 'tile source')
            require(not p % 2 and p+360+2*n <= 360**2, 'tile destination')
    layout = (f'#define SKY_TILES {count}u\n#define SKY_BYTES {len(sky)}u\n'
              f'#define SKY_CRC {meta["crc"]}u\n#define SKY_OFFSETS {{'+
              ','.join(map(str, offsets))+'}\n')
    header = (f'#define PLANE_N {samples}u\n#define PLANE_RECORDS {runs}u\n'
              f'#define PLANE_BYTES {len(planes)}u\n#define PLANE_CRC {zlib.crc32(planes)}u\n')
    return layout, header
