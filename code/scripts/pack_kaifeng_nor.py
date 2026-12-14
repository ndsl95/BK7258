"""Build the opt-in Red Fuji U2 image and its matching read-only AP view."""
import argparse
import ast
import re
import struct
import zlib
from pathlib import Path

BASE, END, STRIDE = 0x600000, 0x685000, 512
FORMATS = {"uint8_t": "B", "int8_t": "b", "uint16_t": "H", "kf_glyph_t": "HHI"}


def numbers(values):
    return ",".join(map(str, values))


def pack(source, output, ap, installer):
    arrays = {}
    payload = bytearray()
    views = []
    for filename in ("kaifeng_assets.inc", "kaifeng_terrain.inc"):
        text = (source / filename).read_text(encoding="utf8")
        for kind, name, dims, body in re.findall(
                r"static const (\w+) (\w+)((?:\[\d*\])+?)\s*=\s*\{(.*?)\};", text, re.S):
            if name in arrays or re.search(r"[^\s{},0-9-]", body):
                raise ValueError(name)
            fmt = FORMATS[kind]
            fields = list(map(int, re.findall(r"-?\d+", body)))
            if name == "gullies":
                # C zero-fills each short path independently after its sentinel.
                rows = ast.literal_eval(body.replace("{", "[").replace("}", "]"))
                if dims != "[6][14][2]" or len(rows) != 6 or any(
                        len(row) > 14 or row[-1] != [0, -1] or any(len(p) != 2 for p in row)
                        for row in rows):
                    raise ValueError("Unexpected lava paths")
                fields = [v for row in rows for p in row + [[0, 0]]*(14-len(row)) for v in p]
            count = len(fields) // len(fmt)
            data = struct.pack("<" + fmt * count, *fields)
            payload.extend(bytes(-len(payload) % 4))
            offset = len(payload)
            arrays[name] = (offset, len(data))
            payload.extend(data)
            shape = f"[{count}]" if dims == "[]" else dims
            views.append(f"#define {name} (*(const {kind} (*){shape})(kf_bundle + {offset}u))")
            views.append(f'_Static_assert(sizeof({name}) == {len(data)}, "{name} layout");')
    if len(arrays) != 13 or arrays["kf_art"][1] != 360*360 or arrays["kf_map"][1] != 152*228:
        raise ValueError("Incomplete Kaifeng artwork")
    payload.extend(bytes(-len(payload) % 4))
    if BASE + 32 + len(payload) > END:
        raise ValueError("Kaifeng package exceeds its U2 slot")
    checks, crc = [], 0
    for i in range(0, len(payload), STRIDE):
        crc = zlib.crc32(payload[i:i+STRIDE], crc)
        checks.append(crc)
    layout = zlib.crc32("\n".join(views).encode())
    header = struct.pack("<4s7I", b"KFNR", 1, len(payload), crc, layout, 360, 456, STRIDE)
    blob = header + payload
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_bytes(blob)
    declarations = [
        "#pragma once", f"#define KF_BASE {BASE:#x}u", f"#define KF_END {END:#x}u",
        f"#define KF_SIZE {len(payload)}u", f"#define KF_CRC {crc:#010x}u",
        "#ifndef KF_INSTALLER",
        f'_Static_assert(NOR_ASSET_CRC_STRIDE == {STRIDE}, "CRC stride");',
        "static const uint8_t kf_header[] = {" + numbers(header) + "};",
        "static const uint32_t kf_checks[] = {" + numbers(checks) + "};",
        "static const uint8_t *kf_bundle;", *views, "#endif"]
    (ap / "kaifeng_nor_pack.h").write_text("\n".join(declarations) + "\n")
    if installer:
        (ap / "kaifeng_bytes.inc").write_text("".join(
            numbers(blob[i:i+32]) + ",\n" for i in range(0, len(blob), 32)))
    print(f"KFNR U2 {BASE:#x} payload={len(payload)} CRC32={crc:08x} layout={layout:08x}")


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    for name in ("source", "output", "ap"):
        args.add_argument(name, type=Path)
    args.add_argument("--installer", action="store_true")
    pack(**vars(args.parse_args()))
