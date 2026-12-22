"""Catalog and non-flashing entry points for single-theme PCB1_2 NOR builds."""
import argparse
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[2]
ASSETS = ROOT / "doc/round66/assets"
FIVE_PAGE = {1: "starry-night", 32: "fuchun", 40: "kaifeng"}
GALLERY = range(43, 109)
THEMES = (*FIVE_PAGE, *GALLERY)
PROJECTS = {"app": "wb5e_lvgl_pcb1_2_bms_nor", "installer": "bk7258_bms_nor_install"}


def metadata(theme):
    if theme not in THEMES:
        raise ValueError(f"Unsupported NOR theme {theme}")
    folder = ASSETS / str(theme)
    data = json.loads((folder / "theme.json").read_text(encoding="utf-8"))
    if data["id"] != theme:
        raise ValueError(f"Wrong theme ID in {folder}")
    return folder, data


def pages(theme):
    return 5 if theme in FIVE_PAGE else 8


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=["list", "pages", "check", "build", *PROJECTS])
    parser.add_argument("id", nargs="?", type=int)
    parser.add_argument("--output",type=Path)
    args = parser.parse_args()
    if args.output and args.action!="build":
        parser.error("--output is for build only")
    if args.action == "list":
        if args.id is not None:
            parser.error("list takes no ID")
        for theme in THEMES:
            folder, data = metadata(theme)
            print(f"{theme:03}  {pages(theme)}p  {data['name']}  {folder.relative_to(ROOT)}")
        return
    theme = args.id
    if theme not in THEMES:
        parser.error("Use an ID from 'list'")
    metadata(theme)
    if args.action == "build":
        from theme_delivery import delivery
        delivery(theme,(args.output or ROOT/"build/delivery"/str(theme)).resolve())
        return
    if args.action == "pages":
        print(pages(theme))
        return
    env = dict(os.environ, ROUND_HOST_ID=str(theme), BK7258_ROUND_ID=str(theme),
               BK7258_THEME="kaifeng_nor")
    if args.action == "check":
        command = ["bash", "doc/round66/host.sh", "--check"]
    else:
        # Different modes never overwrite each other's application binaries.
        from device_links import protocol_dir
        if args.action == "app":
            env["BK7258_PROTOCOL_DIR"] = protocol_dir()
        mode = "linked" if env.get("BK7258_PROTOCOL_DIR") else "offline"
        filename = "installer.bin" if args.action == "installer" else f"app-{mode}.bin"
        dest = ROOT / "firmware/round66" / str(theme) / filename
        env["BK7258_FIRMWARE_OUTPUT"] = str(dest)
        command = ["bash", "code/scripts/build.sh", PROJECTS[args.action]]
    subprocess.run(command, cwd=ROOT, env=env, check=True)


if __name__ == "__main__":
    main()
