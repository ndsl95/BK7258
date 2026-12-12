import argparse
import re
import struct
import zlib
from pathlib import Path


def prefix_crc_initializer(payload, stride):
    crc = 0
    values = []
    for offset in range(0, len(payload), stride):
        crc = zlib.crc32(payload[offset:offset + stride], crc)
        values.append(f"0x{crc:08x}u")
    rows = ", \\\n".join(
        "    " + ", ".join(values[pos:pos + 8])
        for pos in range(0, len(values), 8)
    )
    return crc, rows


def main():
    parser = argparse.ArgumentParser(description="Package the original LVGL BMS I8 backdrop")
    parser.add_argument("source", type=Path)
    parser.add_argument("binary", type=Path)
    parser.add_argument("header", type=Path)
    args = parser.parse_args()

    width = height = stride = 360
    address = 0x700000
    payload = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})\b", args.source.read_text()))
    if len(payload) != 256 * 4 + stride * height:
        parser.error(f"expected an I8 palette and {width}x{height} pixels, got {len(payload)} bytes")

    crc_stride = 512
    crc, crc_rows = prefix_crc_initializer(payload, crc_stride)
    header = struct.pack("<4s7I", b"BMSI", 1, width, height, stride, 8, len(payload), crc)
    header_values = ", ".join(f"0x{byte:02x}" for byte in header)
    args.binary.parent.mkdir(parents=True, exist_ok=True)
    args.binary.write_bytes(header + payload)
    args.header.parent.mkdir(parents=True, exist_ok=True)
    args.header.write_text(
        "#pragma once\n\n"
        f"#define BMS_NOR_ASSET_ADDRESS 0x{address:06x}u\n"
        f"#define BMS_NOR_HEADER_SIZE {len(header)}u\n"
        f"#define BMS_NOR_IMAGE_WIDTH {width}u\n"
        f"#define BMS_NOR_IMAGE_HEIGHT {height}u\n"
        f"#define BMS_NOR_IMAGE_STRIDE {stride}u\n"
        f"#define BMS_NOR_IMAGE_SIZE {len(payload)}u\n"
        f"#define BMS_NOR_IMAGE_CRC32 0x{crc:08x}u\n"
        f"#define BMS_NOR_CRC_STRIDE {crc_stride}u\n"
        f"#define BMS_NOR_PREFIX_CRC_INITIALIZER {{ \\\n{crc_rows} \\\n}}\n"
        f"#define BMS_NOR_HEADER_INITIALIZER {{ {header_values} }}\n",
        encoding="ascii",
    )
    print(f"BMS I8 payload {len(payload)} bytes, CRC32 {crc:08x}, NOR address 0x{address:06x}")


if __name__ == "__main__":
    main()
