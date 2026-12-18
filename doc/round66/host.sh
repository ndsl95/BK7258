#!/bin/bash
# Exercise the same C installer, NOR reader, splash and eight-page render harness.
set -eu
cd "$(dirname "$0")"
root=$(realpath ../..)
round_pages=$(python3 "$root/code/scripts/theme_catalog.py" pages "${ROUND_HOST_ID:-43}")
source_dir="$root/doc/bk7258-kaifeng-20261214"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/doc/test/common" bench
ln -s "$root/code" "$work/code"
cp ../bk7258-kaifeng-nor-20261215/nor_test.h "$work/doc/test/"
project_args=()
if [[ ${1:-} == --project ]]; then
    [[ $round_pages == 5 && $# == 3 && "$2" == /* && "$3" == /* ]] || exit 1
    project_args=(--project "$2")
fi
python3 "$root/code/scripts/pack_round66.py" "${ROUND_HOST_ID:-43}" "$work/image.bin" "$work/doc/test" --installer "${project_args[@]}"
cp render.c "$source_dir"/render.sh "$work/doc/test"
if [[ $round_pages == 5 ]]; then
    cp ../starry-five/firmware/host.h "$work/doc/test/"
    if [[ -n "${SCENE21_PREVIEW:-}" && "${ROUND_HOST_ID}" == 1 ]]; then
        export BK7258_SCENE_DIR="${BK7258_SCENE_DIR:-$root/build/themes/001-starry-night}"
        mkdir -p "$SCENE21_PREVIEW"
        export SCENE21_PREVIEW=$(realpath "$SCENE21_PREVIEW")
        python3 "$root/code/tools/theme_compiler/smooth/sdk_headers.py" "$work/doc/test"
        cp ../starry-five/firmware/scene21.h "$work/doc/test/"
        sed -i '1i#define SF_SCENE_PREVIEW 1\n#define theme_render preview_background' "$work/doc/test/render.c"
    fi
    sed -i '1i#define DASHBOARD_STARRY_FIVE 1' "$work/doc/test/render.c"
fi
if [[ ${1:-} == --gallery ]]; then
    # Use the exact per-theme boot palette and pixels in the shared host
    # executable. The firmware header and target build are left untouched.
    cp gallery_frames.h "$work/doc/test/"
    sed -i '1i#define ROUND_GALLERY' "$work/doc/test/render.c"
    sed -i '/^static const .* boot_\(colors\|pixels\)\[/s/^static const /static /' "$work/doc/test/kaifeng_nor_pack.h"
    export ROUND_BOOT_DIR="$work/boot"
    python3 gallery.py boot "$ROUND_BOOT_DIR"
fi
cat > "$work/doc/test/common/bk_err.h" <<'EOF'
#pragma once
typedef int bk_err_t;
#define BK_OK 0
#define BK_FAIL (-1)
#define BK_ERR_PARAM (-2)
#define BK_LOGE(...) ((void)0)
#define BK_LOGW(...) ((void)0)
#define BK_RETURN_ON_ERR(x) do {int rc_=(x);if(rc_)return rc_;}while(0)
#define rtos_delay_milliseconds(x) lv_tick_inc(x)
EOF
cat > "$work/doc/test/lv_vendor.h" <<'EOF'
#define lv_vendor_disp_lock() ((void)0)
#define lv_vendor_disp_unlock() ((void)0)
typedef struct {uint8_t *frame;} frame_buffer_t;
static frame_buffer_t store_mock;
static frame_buffer_t *frame_buffer_display_malloc(size_t n){
 store_mock.frame=malloc(n);return &store_mock;
}
static void frame_buffer_display_free(frame_buffer_t *p){free(p->frame);}
EOF
sed -n '/^static const uint8_t image/,/^static void task/{ /^static void task/!p; }'  "$root/code/projects/bk7258_bms_nor_install/ap/kaifeng_install.c" > "$work/doc/test/installer.inc"
sed -i '/^wd=/c wd="$ROUND_WORK"' "$work/doc/test/render.sh"
sed -i '/^trap/d' "$work/doc/test/render.sh"
export ROUND_WORK=$work
export ROUND_MOTION_SOURCE=1
export ROUND_ART_DIR="$root/doc/round66/assets"
cp five_capture.h "$work/doc/test/"
if [[ ${1:-} == --project ]]; then
    if [[ -d "$2/assets" ]]; then
        mkdir "$work/assets"
        ln -s "$2/assets" "$work/assets/$ROUND_HOST_ID"
        export ROUND_ART_DIR="$work/assets"
    fi
    sed -i '/^gcc /s/gcc /gcc -DPROJECT_CAPTURE /; /^mkdir -p board/,$d' "$work/doc/test/render.sh"
    bash "$work/doc/test/render.sh"
    (cd "$work"; ./render-kf "$work/image.bin" "$3")
    exit 0
fi
if [[ ${1:-} == --native ]]; then
    [[ ${ROUND_HOST_ID:-} == 1 && -z ${SCENE21_PREVIEW:-} ]] || exit 1
    mkdir -p "$root/build/native/frames"
    cp native_capture.h "$work/doc/test/"
    python3 "$root/code/tools/theme_compiler/native_pack.py" --sdk "$work/doc/test"
    sed -i '/^gcc /s/gcc /gcc -DDASHBOARD_NATIVE -DNATIVE_CAPTURE /; /^gcc /s/-lm -o/-lm -lcrypto -o/; /^mkdir -p board/,$d' "$work/doc/test/render.sh"
    bash "$work/doc/test/render.sh"
    dest="$root/build/native/frames"
    if [[ $# == 3 ]]; then
        "$work/render-kf" "$2" "$3"
        exit 0
    fi
    "$work/render-kf" basic "$dest/basic.raw"
    for package in "$root"/build/native/*.bktheme; do
        "$work/render-kf" "$package" "$dest/$(basename "$package" .bktheme).raw"
    done
    sed -n '/^gcc /p' "$work/doc/test/render.sh" | sed 's/-DDASHBOARD_NATIVE //g' > "$work/link.sh"
    for theme in 32 40; do
        python3 "$root/code/scripts/pack_round66.py" "$theme" "$work/image.bin" "$work/doc/test" --installer
        (cd "$work/doc/test"; wd=$work; ap="$root/code/projects/wb5e_lvgl/ap"; source "$work/link.sh")
        "$work/render-kf" "$root/build/native/0$theme.bktheme" "$work/reference.raw"
        cmp "$work/reference.raw" "$dest/0$theme.raw"
        echo "PASS $theme matched all 36 reference frames"
    done
    exit 0
fi
bash "$work/doc/test/render.sh"
if [[ ${1:-} == --check || -n "${SCENE21_PREVIEW:-}" ]]; then exit 0; fi
if [[ $round_pages == 5 ]]; then
    python3 ../starry-five/firmware/frames.py "$work/doc/test/board"
    exit 0
fi
mkdir -p "$work/results/43"
cp "$work/doc/test/board/"page*.raw "$work/results/43/"
export root work
seq 44 108 | xargs -P 6 -n1 bash -ec '
 mkdir -p "$work/results/$1"
 cd "$work/results/$1"
 echo checking "$1"
 "$work/render-kf" "$root/firmware/round66/$1/u2.bin"
' _
if [[ ${1:-} == --gallery ]]; then
    python3 gallery.py frames "$work/results"
else
    python3 preview.py "$work/results"
fi
