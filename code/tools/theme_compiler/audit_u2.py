"""Audit an offline U2 dump. Never write to the input or to a device."""
import argparse
import hashlib
import json
from pathlib import Path
from native_pack import ROOT, HEADER, FONT_EXT, verify

START, END = 0x100000, 0xf00000
OWNER = b'BK7258-BKN2-100000-E00000-v1\0'
HERE = Path(__file__).parent


def audit(raw):
    if len(raw) != 0x1000000:
        raise ValueError('Expected a 16 MiB raw U2 dump')
    if raw.startswith(OWNER, START):
        raise ValueError('Already BKN2. Use the device upload page.')
    work = bytearray(raw)
    old = (ROOT/'firmware/round66/1/u2.bin').read_bytes()
    if work.startswith(old, 0x600000):
        print('Recognised legacy 001 at 0x600000')
        work[0x600000:0x600000+len(old)] = b'\xff'*len(old)
    anim = json.loads((HERE/'smooth/scene21.json').read_text())['animation.bin']
    end = 0x800000 + anim['size']
    if hashlib.sha256(work[0x800000:end]).hexdigest() == anim['sha256']:
        print('Recognised Scene21 at 0x800000')
        work[0x800000:end] = b'\xff'*anim['size']
    blank = b'\xff'*4096
    unknown = [i for i in range(START, END, 4096) if work[i:i+4096] != blank]
    if unknown:
        raise ValueError(f'{len(unknown)} unknown sectors, first {unknown[0]:#x}, last {unknown[-1]:#x}')
    return work


def migrate(raw, package=None):
    work = audit(raw)
    work[START:START+len(OWNER)] = OWNER
    if package is not None:
        k = HEADER.unpack_from(package)[1]
        digest = verify(package, k).hex()
        catalog = json.loads((HERE/'native_catalog.json').read_text('utf8'))
        if not any(r['id'] == k and r['sha256'] == digest and r['size'] + HEADER.unpack_from(package)[7]*FONT_EXT == len(package)
                   and r['bar'] == HEADER.unpack_from(package)[3] for r in catalog):
            raise ValueError('Unapproved theme')
        work[0x101000:0x101040] = package[:64]
        work[0x102000:0x102000+len(package)-64] = package[64:]
    return work


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dump', type=Path)
    parser.add_argument('--output', type=Path)
    parser.add_argument('--theme', type=Path)
    args = parser.parse_args()
    data = migrate(args.dump.read_bytes(), args.theme.read_bytes() if args.theme else None)
    print('Migration check passed')
    if args.output:
        with args.output.open('xb') as f:
            f.write(data)
