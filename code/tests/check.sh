#!/usr/bin/env bash
# Fast checks from a public checkout. No SDK, device, or private modules.
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
theme=code/projects/wb5e_lvgl/ap/themes/001-starry-night
python3 code/scripts/theme_catalog.py list > "$tmp/catalog"
test "$(wc -l < "$tmp/catalog")" -eq 69
test "$(python3 code/scripts/theme_catalog.py pages 1)" = 5
test "$(python3 code/scripts/theme_catalog.py pages 43)" = 8
if python3 code/scripts/theme_catalog.py pages 42 >/dev/null 2>&1; then
    echo 'Unregistered theme accepted' >&2
    exit 1
fi
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$theme" code/tests/starry_motion.c "$theme/motion.c" -lm -o "$tmp/starry"
"$tmp/starry"

cc -std=c11 -O2 -Wall -Wextra -Werror -Icode/projects/wb5e_lvgl/ap/theme_engine code/tests/sky_band.c -lm -o "$tmp/band"
"$tmp/band"
python3 code/tests/imu_edges.py

cc -std=c11 -O2 -Wall -Wextra -Werror -Icode/projects/wb5e_lvgl/ap code/tests/sky_glyphs.c -o "$tmp/glyphs"
"$tmp/glyphs"
cc -std=c11 -O2 -Wall -Wextra -Werror -Icode/projects/wb5e_lvgl/ap code/tests/sky_crc.c -o "$tmp/crc"
"$tmp/crc"
python3 code/tests/sky_dial.py
cc -std=c11 -O2 -Wall -Wextra -Werror -Icode/projects/wb5e_lvgl/cp code/tests/ride_sim.c -o "$tmp/ride"
"$tmp/ride"

engine=code/projects/wb5e_lvgl/ap/theme_engine
python3 code/tools/theme_compiler/web.py "$tmp/theme_web.inc"
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$engine" -I"$tmp" code/tests/theme_wifi.c "$engine/animation_player.c" -lm -o "$tmp/wifi"
"$tmp/wifi"
if command -v node >/dev/null; then
    node code/tests/theme_web.cjs "$tmp/editor.bktheme"
    "$tmp/wifi" "$tmp/editor.bktheme"
fi
