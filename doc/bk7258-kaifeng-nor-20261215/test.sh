#!/bin/bash
# Exercise the same C installer, NOR reader, splash and eight-page render harness.
set -eu
cd "$(dirname "$0")"
root=$(realpath ../..)
source_dir="$root/doc/bk7258-kaifeng-20261214"
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$work/doc/test/common" bench
ln -s "$root/code" "$work/code"
cp nor_test.h "$work/doc/test/"
python3 "$root/code/scripts/pack_kaifeng_nor.py" "$source_dir" "$work/image.bin" "$work/doc/test" --installer
cp "$source_dir"/{render.c,render.sh} "$work/doc/test"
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
sed -i '1i#define DASHBOARD_KAIFENG_NOR
/#include "kaifeng.c"/a#include "nor_test.h"
/lv_display_set_flush_cb(d,flush);/a test_nor();' "$work/doc/test/render.c"
bash "$work/doc/test/render.sh"
cp "$work/doc/test/board/"*.raw bench/
