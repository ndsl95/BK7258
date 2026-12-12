import argparse
import re
import struct
from pathlib import Path

from pack_bms_backdrop import prefix_crc_initializer


ASSET_ADDRESS = 0x600000
ASSET_LIMIT = 0x690000  # Start of the glyph bitmap resource.
ALIGNMENT = 32
CRC_STRIDE = 512
IMAGE_NAMES = ("hyperx_backplate", "hyperx_illuminated", *(f"hyperx_digit_{i}" for i in range(10)))
DESCRIPTOR = re.compile(
    r"const lv_image_dsc_t (hyperx_\w+)\s*=\s*\{\s*\.header\s*=\s*\{\s*"
    r"\.magic\s*=\s*LV_IMAGE_HEADER_MAGIC,\s*\.cf\s*=\s*(LV_COLOR_FORMAT_RGB565(?:A8)?),\s*"
    r"\.w\s*=\s*(\d+),\s*\.h\s*=\s*(\d+),\s*\.stride\s*=\s*(\d+)\s*\},\s*"
    r"\.data_size\s*=\s*sizeof\(\1_data\),\s*\.data\s*=\s*\1_data\s*\};"
)
ARRAY = re.compile(r"static const uint8_t (hyperx_\w+)_data\[\]\s*=\s*\{(.*?)\};", re.DOTALL)


def write_output(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.is_file() or path.read_bytes() != data:
        path.write_bytes(data)


def pack_images(source):
    arrays = dict(ARRAY.findall(source))
    descriptors = {item[0]: item[1:] for item in DESCRIPTOR.findall(source)}
    if set(arrays) != set(IMAGE_NAMES) or set(descriptors) != set(IMAGE_NAMES):
        raise ValueError("expected the dashboard backplate, illuminated layer and all ten digit images")

    payload = bytearray()
    image_rows = []
    for name in IMAGE_NAMES:
        fmt, width, height, stride = descriptors[name]
        values = [value.strip() for value in arrays[name].split(",") if value.strip()]
        if any(not re.fullmatch(r"0x[0-9a-fA-F]{2}", value) for value in values):
            raise ValueError(f"{name} contains a non-byte initializer")
        data = bytes(int(value, 16) for value in values)
        bytes_per_row = int(stride) + (int(width) if fmt.endswith("A8") else 0)
        if len(data) != bytes_per_row * int(height):
            raise ValueError(f"{name} size does not match its image descriptor")

        payload.extend(bytes(-len(payload) % ALIGNMENT))
        offset = len(payload)
        payload.extend(data)
        image_rows.append(f"    X({name}, {fmt}, {width}, {height}, {stride}, {offset}u, {len(data)}u)")
    # Keep the final SPI DMA transaction word-aligned as well.
    payload.extend(bytes(-len(payload) % ALIGNMENT))
    return payload, " \\\n".join(image_rows)


def main():
    parser = argparse.ArgumentParser(description="Pack the original dashboard images for external NOR")
    parser.add_argument("source", type=Path)
    parser.add_argument("binary", type=Path)
    parser.add_argument("header", type=Path)
    parser.add_argument("--installer-bytes", type=Path)
    args = parser.parse_args()
    try:
        payload, images = pack_images(args.source.read_text(encoding="utf-8"))
    except ValueError as error:
        parser.error(str(error))

    crc, crc_rows = prefix_crc_initializer(payload, CRC_STRIDE)
    header = struct.pack("<4s7I", b"HXPI", 1, len(IMAGE_NAMES), len(payload), crc, ALIGNMENT, 0, 0)
    package = header + payload
    if ASSET_ADDRESS + len(package) > ASSET_LIMIT:
        parser.error("dashboard images exceed their NOR allocation")

    header_values = ", ".join(f"0x{byte:02x}" for byte in header)
    metadata = (
        "#pragma once\n\n"
        f"#define HYPERX_NOR_ADDRESS 0x{ASSET_ADDRESS:06x}u\n"
        f"#define HYPERX_NOR_HEADER_SIZE {len(header)}u\n"
        f"#define HYPERX_NOR_IMAGE_COUNT {len(IMAGE_NAMES)}u\n"
        f"#define HYPERX_NOR_PAYLOAD_SIZE {len(payload)}u\n"
        f"#define HYPERX_NOR_CRC32 0x{crc:08x}u\n"
        f"#define HYPERX_NOR_CRC_STRIDE {CRC_STRIDE}u\n"
        f"#define HYPERX_NOR_HEADER_INITIALIZER {{ {header_values} }}\n"
        f"#define HYPERX_NOR_PREFIX_CRC_INITIALIZER {{ \\\n{crc_rows} \\\n}}\n"
        f"#define HYPERX_NOR_IMAGES(X) \\\n{images}\n"
    )
    write_output(args.binary, package)
    write_output(args.header, metadata.encode("ascii"))
    if args.installer_bytes:
        rows = (
            ",".join(f"0x{byte:02x}" for byte in package[pos:pos + 24])
            for pos in range(0, len(package), 24)
        )
        write_output(args.installer_bytes, (",\n".join(rows) + "\n").encode("ascii"))
    print(f"{len(IMAGE_NAMES)} dashboard images, {len(payload)} bytes, CRC32 {crc:08x}, NOR address 0x{ASSET_ADDRESS:06x}")


if __name__ == "__main__":
    main()
