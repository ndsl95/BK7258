"""Host checks for backend selection and mixed/stale AP rejection."""
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import device_links as links


def reject(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("unexpected backend accepted")


with TemporaryDirectory() as tmp, patch.dict(os.environ):
    root = Path(tmp)
    links.ROOT = root
    os.environ.pop("BK7258_PROTOCOL_DIR", None)
    os.environ.pop("BK7258_REQUIRE_RUST", None)
    assert not links.protocol_dir()
    os.environ["BK7258_REQUIRE_RUST"] = "1"
    reject(links.protocol_dir)
    cfg = root / ".bk7258-protocol-dir"
    cfg.write_text(str(root))
    reject(links.protocol_dir)
    (root / "rust").mkdir()
    (root / "rust/build.py").touch()
    assert links.protocol_dir() == str(root.resolve())
    os.environ["BK7258_PROTOCOL_DIR"] = ""
    reject(links.protocol_dir)
    os.environ["BK7258_REQUIRE_RUST"] = "0"
    assert not links.protocol_dir()

    mapping = root / "app.map"
    mapping.write_text("")
    with patch.object(links.subprocess, "check_output") as output:
        output.side_effect = ["bms_ble_offline.c.obj", ""]
        links.verify(root, False)
        symbols = "".join(f"00000000 T {name}\n" for name in links.ENTRIES)
        origins = "".join(f"{name} /lib/{links.LIB}(rust_single.o)\n" for name in links.ENTRIES)
        mapping.write_text(origins)
        output.side_effect = ["bms_ble.c.obj", symbols]
        links.verify(root, True)
        for bad in ("", symbols + symbols, symbols.replace(" T ", " W ")):
            output.side_effect = ["bms_ble.c.obj", bad]
            reject(links.verify, root, True)
        for extra in (origins, "ant_status.c.obj", "bms_ble_offline.c.obj"):
            mapping.write_text(origins + extra)
            output.side_effect = ["bms_ble.c.obj", symbols]
            reject(links.verify, root, True)
        mapping.write_text(origins)
        output.side_effect = ["bms_ble.c.obj\nfardriver.c.obj", symbols]
        reject(links.verify, root, True)
        output.side_effect = ["bms_ble_offline.c.obj", ""]
        reject(links.verify, root, False)
        mapping.write_text(origins.replace("rust_single.o", "old.o"))
        output.side_effect = ["bms_ble.c.obj", symbols]
        reject(links.verify, root, True)
        mapping.write_text("binding_store.c.obj")
        output.side_effect = ["bms_ble_offline.c.obj", ""]
        reject(links.verify, root, False)
print("PASS device selection, private dependency and stale backend checks")
