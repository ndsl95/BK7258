#!/usr/bin/env bash
# Fast checks from a public checkout. No SDK, device, or private modules.
set -eu
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
python3 -B code/tests/device_backend.py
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
python3 code/tests/scene_copy.py
python3 code/tests/scene_cache.py
for batch in matrix round; do
    python3 code/tests/ride_bench.py "doc/performance/starry-night/data/scene21-copy-$batch.txt" --parts > "$tmp/$batch.csv"
done
test "$(wc -l < "$tmp/matrix.csv")" -eq 25
test "$(wc -l < "$tmp/round.csv")" -eq 13
for batch in capped free highway city; do
    python3 code/tests/ride_bench.py "doc/performance/starry-night/data/scene21-cores-$batch.txt" --parts > "$tmp/cores-$batch.csv"
done
test "$(wc -l < "$tmp/cores-capped.csv")" -eq 13
test "$(wc -l < "$tmp/cores-free.csv")" -eq 13
test "$(wc -l < "$tmp/cores-highway.csv")" -eq 25
test "$(wc -l < "$tmp/cores-city.csv")" -eq 5
python3 code/tests/ride_bench.py doc/performance/starry-night/data/scene21-small-stars.txt --parts > "$tmp/stars.csv"
test "$(wc -l < "$tmp/stars.csv")" -eq 19
python3 code/tests/ride_bench.py doc/performance/starry-night/data/scene21-cache40.txt --parts > "$tmp/cache40.csv"
test "$(wc -l < "$tmp/cache40.csv")" -eq 17
for trial in screen dma compare; do
    python3 code/tests/ride_bench.py "doc/performance/starry-night/data/scene21-bus-$trial.txt" --parts > "$tmp/$trial.csv"
done
test "$(wc -l < "$tmp/screen.csv")" -eq 22
test "$(wc -l < "$tmp/dma.csv")" -eq 15
test "$(wc -l < "$tmp/compare.csv")" -eq 37
cc -std=c11 -O2 -Wall -Wextra -Werror -Icode/projects/wb5e_lvgl/cp code/tests/ride_sim.c -o "$tmp/ride"
"$tmp/ride"

engine=code/projects/wb5e_lvgl/ap/theme_engine
python3 code/tools/theme_compiler/web.py "$tmp/theme_web.inc"
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$engine" -I"$tmp" code/tests/theme_wifi.c "$engine/animation_player.c" -lm -o "$tmp/wifi"
"$tmp/wifi"
for mode in OTA_BASIC WHOLE_OTA; do
    cc -std=c11 -Wall -Wextra -Werror -D"$mode" -Icode/projects/wb5e_lvgl/ap code/tests/whole_choice.c -o "$tmp/choice"
    "$tmp/choice"
done
python3 -B code/tests/agent_theme.py
