#!/bin/bash
# Use the same application source and LVGL harness for previews and checks.
set -eu
cd "$(dirname "$0")/../round66"
motion=$(realpath ../round66-motion)
export output="${ROUND_FRAME_DIR:-$motion/frames}"
mkdir -p "$output"
source <(sed '/^cd /d; /^bash "\$work\/doc\/test\/render.sh"/,$d' host.sh)
testdir="$work/doc/test"
if [[ ${1:-} == --bars ]]; then
    shift
    cp "$motion"/{bake.h,motorcycle.h} "$testdir/"
    sed -i '/^int main(/i#include "bake.h"
    /for(int y=0;y<360;y++)for(int x=0;x<360;x++)bg/i\ return bake_bar(atoi(argv[2]),argv[3]);' "$testdir/render.c"
    grep -q 'return bake_bar' "$testdir/render.c"
    if (( !$# )); then set -- {67..78}; fi
    export baker=1
else
    cp "$motion/cycle.h" "$testdir/"
    sed -i '/motor=m;elapsed=0;/a#include "cycle.h"' "$testdir/render.c"
    grep -q 'cycle.h' "$testdir/render.c"
    if (( !$# )); then set -- {43..108}; fi
    export baker=0
fi
sed -i '/^"\$wd\/render-kf"$/d' "$testdir/render.sh"
bash "$testdir/render.sh"
export root work
printf '%s\n' "$@" | xargs -P 6 -n1 bash -ec '
  [[ $1 =~ ^[0-9]+$ && ( $1 == 1 || $1 == 32 || $1 == 40 || ( $1 -ge 43 && $1 -le 108 ) ) ]]
  cd "$work"
  image="$root/firmware/round66/$1/u2.bin"
  if (( baker )); then
    [[ $1 -ge 67 && $1 -le 78 ]]
    ./render-kf "$image" "$1" "$1.bar"
    cp "$1.bar" "$root/doc/round66/assets/$1/speed.bar"
  else
    ./render-kf "$image" "$1" > "$1.log" || { cat "$1.log"; exit 1; }
    gzip -1 -c "$1.raw" > "$output/$1.raw.gz"
    if [[ $1 == 32 || $1 == 40 ]]; then gzip -1 -c background.raw > "$output/$1-bg.raw.gz";fi
    echo "LVGL $1"
  fi
' _
