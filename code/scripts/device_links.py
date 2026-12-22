"""Choose one device backend and verify the AP before exporting firmware."""
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
LIB = "libdashboard_rust.a"
ENTRIES = ("ant_feed", "ant_status_request", "fd_feed", "fd_expire", "fd_command")


def protocol_dir():
    # A private job must not silently produce an offline package on a fresh checkout.
    required = os.environ.get("BK7258_REQUIRE_RUST", "0")
    if required not in ("0", "1"):
        raise ValueError("Expected BK7258_REQUIRE_RUST=0 or 1")
    value = os.environ.get("BK7258_PROTOCOL_DIR")
    if value is None:
        local = ROOT / ".bk7258-protocol-dir"
        if local.exists():
            value = local.read_text().strip()
            if not value or not Path(value).is_absolute() or "\n" in value:
                raise ValueError("Invalid local device configuration, expected an absolute directory")
    if not value:
        if required == "1":
            raise ValueError("Rust required, refusing an offline build without a provider")
        return ""
    folder = Path(value).resolve(strict=True)
    if not (folder / "rust/build.py").is_file():
        raise ValueError("Private Rust build provider missing, refusing a C or offline fallback")
    return str(folder)


def verify(ap, linked):
    objects = {Path(name).name for name in subprocess.check_output(
        ["ar", "t", ap / "armino/ap/libap.a"], text=True).splitlines()}
    symbols = subprocess.check_output(["nm", "--defined-only", ap / "app.elf"], text=True)
    mapping = (ap / "app.map").read_text(errors="replace")
    if {"ant_status.c.obj", "fardriver.c.obj"} & objects or re.search(
            r"(ant_status|fardriver)\.c\.obj\b", mapping):
        raise ValueError("Unexpected C protocol implementation in the AP")
    required = "bms_ble.c.obj" if linked else "bms_ble_offline.c.obj"
    if objects & {"bms_ble.c.obj", "bms_ble_offline.c.obj"} != {required}:
        raise ValueError("Stale or mixed device backends")
    wrong = "bms_ble_offline.c.obj" if linked else "bms_ble.c.obj"
    if wrong in mapping:
        raise ValueError("Wrong device adapter in AP link map")
    if not linked and ("binding_store.c.obj" in objects or "binding_store.c.obj" in mapping or LIB in mapping):
        raise ValueError("Private modules in offline build")
    for entry in ENTRIES:
        definitions = re.findall(rf"^[0-9a-fA-F]+ (\S) {entry}$", symbols, re.M)
        origins = re.findall(rf"^{entry}[ \t]+(.+)$", mapping, re.M)
        if linked:
            valid = (len(definitions) == 1 and definitions[0] in ("T", "D")
                     and len(origins) == 1 and Path(origins[0].strip()).name == LIB + "(rust_single.o)")
        else:
            valid = not definitions and not origins
        if not valid:
            raise ValueError(f"Unexpected device symbol or origin for {entry}")
    print(">>> verified device backend:", "rust-low-stack" if linked else "offline")


if __name__ == "__main__":
    if sys.argv[1:] == ["resolve"]:
        print(protocol_dir())
    elif len(sys.argv) == 4 and sys.argv[1] == "verify" and sys.argv[3] in ("ON", "OFF"):
        verify(Path(sys.argv[2]), sys.argv[3] == "ON")
    else:
        sys.exit("Usage: device_links.py resolve | verify AP_BUILD ON|OFF")
