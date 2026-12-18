"""Export a small, device-readable TAP1 home background. No board I/O."""
import argparse
from pathlib import Path
import struct
import zlib

LIMIT = 0x80000 - 256
PARKED = 360 * 360 * 2
HEADER = struct.Struct('<4sHHII4H')


def validate(blob):
    if len(blob) < HEADER.size + PARKED:
        raise ValueError('truncated animation')
    magic, w, h, n, crc, *counts = HEADER.unpack_from(blob)
    if (magic, w, h) != (b'TAP1', 360, 360) or not all(1 <= x <= 256 for x in counts):
        raise ValueError('expected 360x360 TAP1 with four tiers')
    body = blob[HEADER.size:]
    if n > 32400 or len(body) != PARKED + n * (34 + 2 * sum(counts)) or zlib.crc32(body) != crc:
        raise ValueError('invalid TAP1 length or CRC')
    ids = struct.unpack_from(f'<{n}H', body, PARKED)
    if any(i >= 32400 for i in ids) or any(a >= b for a,b in zip(ids,ids[1:])):
        raise ValueError('invalid tile order')
    return n, counts


def compact(blob):
    """Keep the parked image, subsample each tier and retain high-motion tiles."""
    import numpy as np
    n, counts = validate(blob)
    start = HEADER.size + PARKED
    ids = np.frombuffer(blob, '<u2', n, start)
    palette = np.frombuffer(blob, '<u2', n*16, start+2*n).reshape(n,16)
    codes = np.frombuffer(blob, 'u1', offset=start+34*n).reshape(sum(counts),n,2)
    keep = [min(x, 8) for x in counts]
    frames = []
    offset = 0
    for count, k in zip(counts,keep):
        frames.extend(offset + i*count//k for i in range(k))
        offset += count
    codes = codes[frames]
    capacity = (LIMIT-start)//(34+2*len(frames))
    # Rank by RGB variance across frames. Unselected blocks keep parked pixels.
    score = np.zeros(n)
    for shift in (0,4):
        colors = palette[np.arange(n)[:,None],(codes>>shift)&15]
        for bit,mask in ((11,31),(5,63),(0,31)):
            score += (((colors>>bit)&mask)/mask).var(axis=0).sum(axis=1)
    chosen = np.sort(np.argsort(-score,kind='stable')[:capacity])
    body = (blob[HEADER.size:start] + ids[chosen].tobytes() +
            palette[chosen].tobytes() + codes[:,chosen].tobytes())
    return HEADER.pack(b'TAP1',360,360,len(chosen),zlib.crc32(body),*keep) + body


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('--compact',action='store_true',help='allow fewer moving tiles and frames')
    args = parser.parse_args()
    blob = args.source.read_bytes()
    n,counts = validate(blob)
    if len(blob)>LIMIT:
        if not args.compact:
            parser.error(f'{len(blob)} bytes exceed {LIMIT}. Use --compact for a lossy preview.')
        blob = compact(blob)
    m,levels = validate(blob)
    if len(blob)>LIMIT:
        parser.error('slot overflow')
    with args.output.open('xb') as f:
        f.write(blob)
    print(f'{n} -> {m} animated tiles, {counts} -> {levels}, {len(blob)}/{LIMIT} bytes')


if __name__ == '__main__':
    main()
