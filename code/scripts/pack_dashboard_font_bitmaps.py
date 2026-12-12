import argparse
import re
import struct
from pathlib import Path

from pack_bms_backdrop import prefix_crc_initializer
from pack_hyperx_assets import write_output


ASSET_ADDRESS = 0x690000
ASSET_LIMIT = 0x700000
ALIGNMENT = 32
CRC_STRIDE = 512


def separate_bitmap(source, bitmap, descriptor, bind):
    array = re.compile(
        rf"^static (?:LV_ATTRIBUTE_LARGE_CONST )?const uint8_t {bitmap}\[\]\s*=\s*"
        r"\{(.*?)^\};\n",
        re.MULTILINE | re.DOTALL,
    )
    matches = list(array.finditer(source))
    if len(matches) != 1:
        raise ValueError(f"expected one glyph bitmap array named {bitmap}")
    match = matches[0]
    initializer = re.sub(r"/\*.*?\*/", "", match[1], flags=re.DOTALL)
    values = [value.strip() for value in initializer.split(",") if value.strip()]
    if not values or any(not re.fullmatch(r"0x[0-9a-fA-F]{1,2}", value) for value in values):
        raise ValueError(f"{bitmap} contains an invalid glyph byte")
    pixels = bytes(int(value, 16) for value in values)
    source = source[:match.start()] + source[match.end():]

    # Keep the glyph metrics, character map and kerning tables in the source.
    # The descriptor alone becomes writable so its bitmap pointer can be bound on boot.
    source, descriptors = re.subn(
        rf"^static const lv_font_fmt_txt_dsc_t {descriptor}\b",
        f"static lv_font_fmt_txt_dsc_t {descriptor}",
        source,
        flags=re.MULTILINE,
    )
    source, bitmap_pointers = re.subn(
        rf"\.glyph_bitmap\s*=\s*{bitmap}\b", ".glyph_bitmap = NULL", source
    )
    if descriptors != 1 or bitmap_pointers != 1:
        raise ValueError(f"expected one {descriptor} descriptor for {bitmap}")
    source += (
        f"\nvoid {bind}(const uint8_t *bitmap)\n"
        f"{{\n    {descriptor}.glyph_bitmap = bitmap;\n}}\n"
    )
    return source, pixels


def pack_fonts(bms_font, lvgl_font_dir):
    bms_bitmaps = [
        (f"bitmap_{size}", f"data_{size}", f"dashboard_bind_bms_{size}")
        for size in (11, 13, 19)
    ]
    fonts = [(bms_font, "bms_bluetooth_font_nor.c", bms_bitmaps)]
    for size in (14, 20):
        name = f"lv_font_montserrat_{size}"
        binding = ("glyph_bitmap", "font_dsc", f"dashboard_bind_montserrat_{size}")
        fonts.append((lvgl_font_dir / f"{name}.c", f"{name}_nor.c", [binding]))

    payload = bytearray()
    rows = []
    sources = {}
    bitmap_bytes = 0
    for path, output_name, bitmaps in fonts:
        source = path.read_text(encoding="utf-8")
        source = source.replace('#include "../../lvgl.h"', '#include "lvgl.h"')
        for bitmap, descriptor, bind in bitmaps:
            source, pixels = separate_bitmap(source, bitmap, descriptor, bind)
            payload.extend(bytes(-len(payload) % ALIGNMENT))
            rows.append(f"    X({bind}, {len(payload)}u)")
            payload.extend(pixels)
            bitmap_bytes += len(pixels)
        sources[output_name] = source.encode("utf-8")

    payload.extend(bytes(-len(payload) % ALIGNMENT))
    return payload, rows, sources, bitmap_bytes


def main():
    parser = argparse.ArgumentParser(description="Package the dashboard's LVGL glyph bitmaps")
    parser.add_argument("bms_font", type=Path)
    parser.add_argument("lvgl_font_dir", type=Path)
    parser.add_argument("binary", type=Path)
    parser.add_argument("header", type=Path)
    parser.add_argument("--font-sources", type=Path)
    parser.add_argument("--installer-bytes", type=Path)
    args = parser.parse_args()
    try:
        payload, bitmaps, sources, bitmap_bytes = pack_fonts(args.bms_font, args.lvgl_font_dir)
    except ValueError as error:
        parser.error(str(error))

    crc, crc_rows = prefix_crc_initializer(payload, CRC_STRIDE)
    header = struct.pack("<4s7I", b"GLYF", 1, len(bitmaps), len(payload), crc, ALIGNMENT, 0, 0)
    package = header + payload
    if ASSET_ADDRESS + len(package) > ASSET_LIMIT:
        parser.error("glyph bitmaps exceed their NOR allocation")

    header_values = ", ".join(f"0x{byte:02x}" for byte in header)
    bitmap_rows = " \\\n".join(bitmaps)
    metadata = (
        "#pragma once\n\n"
        f"#define FONT_NOR_ADDRESS 0x{ASSET_ADDRESS:06x}u\n"
        f"#define FONT_NOR_HEADER_SIZE {len(header)}u\n"
        f"#define FONT_NOR_BITMAP_COUNT {len(bitmaps)}u\n"
        f"#define FONT_NOR_PAYLOAD_SIZE {len(payload)}u\n"
        f"#define FONT_NOR_CRC32 0x{crc:08x}u\n"
        f"#define FONT_NOR_CRC_STRIDE {CRC_STRIDE}u\n"
        f"#define FONT_NOR_HEADER_INITIALIZER {{ {header_values} }}\n"
        f"#define FONT_NOR_PREFIX_CRC_INITIALIZER {{ \\\n{crc_rows} \\\n}}\n"
        f"#define FONT_NOR_BITMAPS(X) \\\n{bitmap_rows}\n"
    )
    write_output(args.binary, package)
    write_output(args.header, metadata.encode("ascii"))
    if args.font_sources:
        for name, source in sources.items():
            write_output(args.font_sources / name, source)
    if args.installer_bytes:
        rows = (
            ",".join(f"0x{byte:02x}" for byte in package[pos:pos + 24])
            for pos in range(0, len(package), 24)
        )
        write_output(args.installer_bytes, (",\n".join(rows) + "\n").encode("ascii"))
    print(f"{len(bitmaps)} glyph bitmaps, {bitmap_bytes} bitmap bytes, {len(payload)} padded bytes, "
          f"CRC32 {crc:08x}, NOR address 0x{ASSET_ADDRESS:06x}")


if __name__ == "__main__":
    main()
