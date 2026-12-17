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
