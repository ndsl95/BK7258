#!/bin/bash
# Use the local round66 LVGL harness and U2 images. All instrumentation
# lives in the temporary host build. No target file or package is edited.
set -eu
cd "$(dirname "$0")/../round66"
motion=$(realpath ../round66-motion)
export output="$motion/frames"
mkdir -p "$output"
# Reuse the harness setup, already in its directory.
source <(sed '/^cd /d; /^bash "\$work\/doc\/test\/render.sh"/,$d' host.sh)
ap="$root/code/projects/wb5e_lvgl/ap"
testdir="$work/doc/test"
cp "$ap"/{kaifeng.c,round66.h} "$motion"/{motion.h,motorcycle.h,cycle.h} "$testdir/"
sed -i '/^static void home(void)/i#include "motion.h"
 s/atmosphere();gauge();indicators();/preview_art();preview_gauge();indicators();/' "$testdir/round66.h"
sed -i '/motor=m;elapsed=0;/a#include "cycle.h"' "$testdir/render.c"
grep -q 'preview_art();preview_gauge();' "$testdir/round66.h"
grep -q 'cycle.h' "$testdir/render.c"
sed -i '/^"\$wd\/render-kf"$/d' "$testdir/render.sh"
bash "$testdir/render.sh"
export root work
if (( !$# )); then set -- {43..108}; fi
printf '%s\n' "$@" | xargs -P 6 -n1 bash -ec '
  [[ $1 =~ ^[0-9]+$ && $1 -ge 43 && $1 -le 108 ]]
  cd "$work"
  ./render-kf "$root/firmware/round66/$1/u2.bin" "$1" > "$1.log" || { cat "$1.log"; exit 1; }
  gzip -1 -c "$1.raw" > "$output/$1.raw.gz"
  echo "LVGL $1"
' _
