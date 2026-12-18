#!/bin/bash
set -eu
cd "$(dirname "$0")"
wd=$(mktemp -d)
trap 'rm -rf -- "$wd"' EXIT
(
cd "$wd"
cp -r "${BK7258_SDK_ROOT:-/root/bk7258}"/ap/components/lvgl/lvgl_v9 lvgl
cd lvgl
sed -i 's/\r$//' lv_conf.h
printf '#define LV_VER_RES 360\n#define LV_HOR_RES 360\n#define lv_dma_stop_memcpy_last_frame() ((void)0)\n' > lv_copy_method.h
sed -i -e 's/LV_STDLIB_CUSTOM$/LV_STDLIB_CLIB/' -e 's|<common/bk_assert.h>|<assert.h>|' -e 's/BK_ASSERT(0)/assert(0)/' lv_conf.h
mkdir obj
find src -name "*.c" -not -path "src/drivers/*" -not -path "src/libs/thorvg/*" -not -path "src/others/test/*" | xargs -P 10 -n 1 bash -c 'gcc -O1 -w -DLV_CONF_INCLUDE_SIMPLE -I. -ffunction-sections -fdata-sections -c "$0" -o "obj/${0//\//_}.o"'
ar rcs ../liblv.a obj/*.o
)
ap=$(realpath ../../code/projects/wb5e_lvgl/ap)
mkdir -p "$wd"/{os,components,driver}
echo '#define rtos_get_time lv_tick_get' > "$wd/os/os.h"
echo '#define BK_LOGI(tag,...) printf(__VA_ARGS__)' > "$wd/components/system.h"
cat > "$wd/driver/mailbox_channel.h" << EOF
typedef struct {struct {int cmd;} hdr; uint32_t param1,param2;} mb_chnl_cmd_t;
#define mb_chnl_open(...) 0
#define mb_chnl_ctrl(...) 0
EOF
gcc -include stdlib.h -Dpsram_malloc=malloc -Dpsram_realloc=realloc -g -O1 -I"$wd/lvgl" -I"$wd" -I"$ap" -I. -DLV_CONF_INCLUDE_SIMPLE -DDASHBOARD_KAIFENG -DKF_HOST -DDASHBOARD_PCB1_2 -DDASHBOARD_BMS_NOR -ffunction-sections -Wl,--gc-sections render.c ${ROUND_MOTION_SOURCE:+"$ap/themes/001-starry-night/motion.c" "$ap/theme_engine/animation_player.c"} "$wd/lvgl/src/stdlib/lv_mem.c" "$wd/liblv.a" -lm -o "$wd/render-kf"
mkdir -p board
cd board
"$wd/render-kf"
