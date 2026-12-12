"""Select one theme at build time. Reuse the two stock image slots and font pack."""
from pathlib import Path
import struct
import sys
import zlib
from pack_bms_backdrop import prefix_crc_initializer

art = Path(__file__).resolve().parents[2] / "doc/bk7258-starry-night-20261212"
project, target = sys.argv[1:]
ap = Path(target)
installer = project == "bk7258_bms_nor_install"
if not installer and project != "wb5e_lvgl_pcb1_2_bms_nor":
    raise ValueError("Starry Night requires the PCB1_2 NOR project")


def package(name, prefix, magic, size, index, address):
    data = (art / "nor" / name).read_bytes()
    fields = struct.unpack("<4s7I", data[:32])
    crc, rows = prefix_crc_initializer(data[32:], 512)
    filename = prefix + "_nor_pack.h"
    meta = (art / "nor" / filename).read_text()
    if (fields[0] != magic or fields[1] != 1 or len(data) != size or
            fields[index] != crc or rows not in meta or f"0x{address:x}u" not in meta or
            ", ".join(f"0x{b:02x}" for b in data[:32]) not in meta):
        raise ValueError("Mismatched image or metadata " + name)
    if installer and prefix == "hyperx":
        meta += "\n#define STARRY_INSTALL 1\n"
    (ap / filename).write_text(meta)
    print(f"STARRY {name} address={address:06x} bytes={size} crc={crc:08x}")
    return data


def include(name, data):
    rows = (",".join(f"0x{x:02x}" for x in data[i:i+24]) for i in range(0, len(data), 24))
    (ap / name).write_text(",\n".join(rows) + "\n")


home = package("hyperx_dashboard_assets.bin", "hyperx", b"HXPI", 543552, 4, 0x600000)
bms = package("bms_backdrop_assets.bin", "bms", b"BMSI", 130656, 7, 0x700000)
if installer:
    include("hyperx_nor_bytes.inc", home)
    include("bms_backdrop.inc", bms[32:])
else:
    shared = (art / "layers/shared.i8").read_bytes()
    if len(shared) != 130624:
        raise ValueError("Bad shared I8 image size")
    include("starry_shared.inc", shared)
    print(f"STARRY shared I8 bytes={len(shared)} crc={zlib.crc32(shared):08x}")
