#!/bin/bash
# 编译 WB5E 工程并导出固件到仓库的 firmware 目录。
# 用法: bash build.sh [wb5e_lvgl|wb5e_lvgl_pcb1_2|wb5e_lvgl_pcb1_2_bms_nor|bk7258_bms_nor_install]
set -euo pipefail
PROJ=${1:-wb5e_lvgl}
TASK_ROOT=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
SDK_ROOT=${BK7258_SDK_ROOT:-/root/bk7258}
firmware_output=$(realpath -m -- "${BK7258_FIRMWARE_OUTPUT:-$TASK_ROOT/firmware/all-app_$PROJ.bin}")
round_pages=
if [[ "${BK7258_THEME:-}" == kaifeng_nor && -n "${BK7258_ROUND_ID:-}" ]]; then
    [[ "$BK7258_ROUND_ID" =~ ^[1-9][0-9]*$ ]] || exit 1
    round_pages=$(python3 "$TASK_ROOT/code/scripts/theme_catalog.py" pages "$BK7258_ROUND_ID")
fi
source_proj=$PROJ
if [[ "$PROJ" == wb5e_lvgl_pcb1_2 || "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]]; then
    source_proj=wb5e_lvgl
fi
project_dir="$SDK_ROOT/projects/$PROJ"
# The source under code/ is authoritative. Only replace changed files so
# incremental builds remain valid and local SDK-only files are preserved.
dual=${BK7258_DUAL_PLAYER:-0}
web=${BK7258_THEME_HTTP:-0}
native=${BK7258_THEME_NATIVE:-0}
if [[ "$native" == 1 ]]; then web=1
elif [[ "$native" != 0 || "$web" != 0 ]]; then
    echo "The background-only editor is retired. Use BK7258_THEME_NATIVE=1 for the compiled catalog." >&2
    exit 1
fi
if [[ "$web" != 0 && ( "$web" != 1 || "$dual" != 1 ) ]]; then
    echo "BK7258_THEME_HTTP=1 requires the 16 MiB 001 dual player"; exit 1
fi
if [[ "${BK7258_U2_ART:-0}" != 0 ]]; then
    [[ "$BK7258_U2_ART" == 1 && "$dual" == 1 && "${BK7258_WHOLE_OTA:-}" =~ ^(basic|starry)$ ]] ||
        { echo "BK7258_U2_ART requires the v5 basic/starry dual player"; exit 1; }
fi
if [[ "$dual" == 1 ]]; then
    [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor && "${BK7258_THEME:-}" == kaifeng_nor && "${BK7258_ROUND_ID:-}" == 1 && "${BK7258_PSRAM_MIB:-16}" == 16 ]] || { echo "Dual player requires 001 NOR with 16 MiB"; exit 1; }
    mkdir -p "$project_dir/ap/theme_engine"
    python3 "$TASK_ROOT/code/tools/theme_compiler/smooth/sdk_headers.py" "$project_dir/ap/theme_engine"
fi
sync_file() {
    local source_file=$1 target_file=$2
    if [[ "$dual" == 1 && "$source_file" == *.c ]] && grep -q DASHBOARD_DUAL_PLAYER "$source_file"; then
        mkdir -p -- "$(dirname -- "$target_file")"
        { echo '#define DASHBOARD_DUAL_PLAYER 1'
          if [[ "${BK7258_THEME_BENCH:-0}" == 1 ]]; then echo '#define THEME_BENCH 1'; fi
          cat "$source_file"; } > "$target_file.dual"
        if ! cmp -s "$target_file.dual" "$target_file"; then cp -- "$target_file.dual" "$target_file"; fi
        rm -f -- "$target_file.dual"
        return
    fi
    if ! cmp -s "$source_file" "$target_file"; then
        mkdir -p -- "$(dirname -- "$target_file")"
        cp -- "$source_file" "$target_file"
    fi
}
if [[ "${BK7258_THEME:-}" != kaifeng && "${BK7258_THEME:-}" != kaifeng_nor &&
      ( "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor || "$PROJ" == bk7258_bms_nor_install ) ]]; then
    python3 "$TASK_ROOT/code/scripts/pack_bms_backdrop.py" \
        "$TASK_ROOT/code/projects/wb5e_lvgl/ap/bms_backdrop.inc" \
        "$TASK_ROOT/firmware/bms_backdrop_assets.bin" "$project_dir/ap/bms_nor_pack.h"
    hyperx_pack_args=()
    if [[ "$PROJ" == bk7258_bms_nor_install ]]; then
        hyperx_pack_args+=(--installer-bytes "$project_dir/ap/hyperx_nor_bytes.inc")
        font_pack_args=(--installer-bytes "$project_dir/ap/font_nor_bytes.inc")
    else
        font_pack_args=(--font-sources "$project_dir/ap")
    fi
    python3 "$TASK_ROOT/code/scripts/pack_hyperx_assets.py" \
        "$TASK_ROOT/code/projects/wb5e_lvgl/ap/hyperx_assets.c" \
        "$TASK_ROOT/firmware/hyperx_dashboard_assets.bin" "$project_dir/ap/hyperx_nor_pack.h" \
        "${hyperx_pack_args[@]}"
    python3 "$TASK_ROOT/code/scripts/pack_dashboard_font_bitmaps.py" \
        "$TASK_ROOT/code/projects/wb5e_lvgl/ap/bms_bluetooth_font.c" \
        "$SDK_ROOT/ap/components/lvgl/lvgl_v9/src/font" \
        "$TASK_ROOT/firmware/dashboard_font_bitmaps.bin" "$project_dir/ap/font_nor_pack.h" \
        "${font_pack_args[@]}"
fi
if [[ "$PROJ" == bk7258_bms_nor_install ]]; then
    for dir in ap/config/bk7258_ap cp/config/bk7258 partitions/bk7258; do
        mkdir -p -- "$project_dir/$dir"
        rsync -a -- "$SDK_ROOT/projects/app/$dir/" "$project_dir/$dir/"
    done
    sync_file "$TASK_ROOT/code/projects/wb5e_lvgl/partitions/bk7258/auto_partitions.csv" \
        "$project_dir/partitions/bk7258/auto_partitions.csv"
    rsync -a -- "$TASK_ROOT/code/projects/$PROJ/" "$project_dir/"
    for file in CMakeLists.txt cp_main.c; do
        sync_file "$TASK_ROOT/code/projects/bk7258_peripheral_test/cp/$file" "$project_dir/cp/$file"
    done
    for file in bms_backdrop.inc bms_spi_nor.c bms_spi_nor.h; do
        if [[ "${BK7258_THEME:-}" == kaifeng_nor && "$file" == bms_backdrop.inc ]]; then continue; fi
        sync_file "$TASK_ROOT/code/projects/wb5e_lvgl/ap/$file" "$project_dir/ap/$file"
    done
fi
if [[ "$source_proj" == wb5e_lvgl ]]; then
    # The tested PCB1_2 Red Fuji NOR board has 16 MiB. Keep the original
    # layout on other builds and allow the 8 MiB module to be selected.
    psram_mhz=120
    ram_csv=partitions/bk7258/ram_regions.csv
    if [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor && "${BK7258_THEME:-}" == kaifeng_nor ]]; then
        psram_mib=${BK7258_PSRAM_MIB:-16}
        case "$psram_mib" in
            8) ;;
            16) ram_csv=partitions/bk7258/ram_regions_16m.csv
                psram_mhz=${BK7258_PSRAM_MHZ:-160}
                [[ "$psram_mhz" == 120 || "$psram_mhz" == 160 ]] || { echo "BK7258_PSRAM_MHZ must be 120 or 160" >&2; exit 1; }
                ;;
            *) echo "BK7258_PSRAM_MIB must be 8 or 16" >&2; exit 1 ;;
        esac
    fi
    while IFS= read -r -d '' source_file; do
        relative_file=${source_file#"$TASK_ROOT/code/projects/$source_proj/"}
        if [[ "$PROJ" != "$source_proj" && "$relative_file" == cp/wifi_local.h ]]; then
            continue
        fi
        case "$relative_file" in
            ap/device_links/*|ap/device_links.cmake|ap/pcb1_2.cmake|ap/ant_status.[ch]|ap/fardriver.[ch]|ap/binding_store.[ch]|ap/bms_ble.c) continue ;;
            partitions/bk7258/ram_regions_16m.csv) continue ;;
            partitions/bk7258/ram_regions.csv) source_file="$TASK_ROOT/code/projects/$source_proj/$ram_csv" ;;
        esac
        sync_file "$source_file" "$project_dir/$relative_file"
    done < <(find "$TASK_ROOT/code/projects/$source_proj" -type f -print0)
    # Kconfig edits below match whole lines, including on Windows checkouts.
    sed -i 's/\r$//' "$project_dir/ap/config/bk7258_ap/config"
    # Always reset the selection when reusing an SDK after a private build.
    links=OFF
    provider=$(python3 "$TASK_ROOT/code/scripts/device_links.py" resolve)
    if [[ -n "$provider" ]]; then
        python3 "$provider/rust/build.py" "$project_dir/ap/device_links"
        links=ON
    fi
    printf 'set(dashboard_device_links %s)\n' "$links" > "$project_dir/ap/device_links.cmake"
    echo ">>> device links: $links"
    if [[ "$PROJ" != "$source_proj" ]]; then
        for file in wheel_test.c wheel_test.h; do
            sync_file "$TASK_ROOT/code/projects/bk7258_screen_test/ap/$file" "$project_dir/ap/$file"
        done
        printf 'set(dashboard_pcb1_2 ON)\n' > "$project_dir/ap/pcb1_2.cmake"
        if [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]]; then
            printf 'set(dashboard_bms_nor ON)\n' >> "$project_dir/ap/pcb1_2.cmake"
        fi
        if [[ "$psram_mhz" == 160 ]]; then
            echo 'set(dashboard_psram_160 ON)' >> "$project_dir/ap/pcb1_2.cmake"
        fi
        if [[ "${BK7258_WHOLE_OTA:-off}" != off ]]; then
            [[ "$dual" == 1 || ( "$BK7258_WHOLE_OTA" == compact && "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor && "$BK7258_THEME" == kaifeng_nor && "$BK7258_ROUND_ID" != 1 && "$psram_mib" == 16 ) ]] || exit 1
            [[ "$web" == 0 && "${BK7258_THEME_BENCH:-0}" == 0 ]] || exit 1
            case "$BK7258_WHOLE_OTA" in
                ocean) echo 'set(ota_ocean ON)' >> "$project_dir/ap/pcb1_2.cmake" ;;
                basic) echo 'set(ota_basic ON)' >> "$project_dir/ap/pcb1_2.cmake" ;;
                starry|compact) ;;
                *) exit 1 ;;
            esac
            echo 'set(whole_ota ON)' >> "$project_dir/ap/pcb1_2.cmake"
            python3 "$TASK_ROOT/code/scripts/whole_ota.py" setup "$project_dir" "$BK7258_OTA_KEY"
        fi
        if [[ "$web" == 1 ]]; then
            echo 'set(dashboard_theme_http ON)' >> "$project_dir/ap/pcb1_2.cmake"
            if [[ "$native" == 1 ]]; then
                echo 'set(dashboard_native ON)' >> "$project_dir/ap/pcb1_2.cmake"
                python3 "$TASK_ROOT/code/tools/theme_compiler/native_pack.py" --sdk "$project_dir/ap"
            fi
            BK7258_THEME_NATIVE="$native" python3 "$TASK_ROOT/code/tools/theme_compiler/web.py" "$project_dir/ap/theme_web.inc"
        fi
        # The SDK default GPIO table omits QSPI1 IO1. Use the known PCB1_2 screen-test mapping.
        gpio_config="$project_dir/ap/config/bk7258_ap/usr_gpio_cfg.h"
        if ! grep -Eq '^[[:space:]]*[{]GPIO_5,' "$gpio_config"; then
            awk '
                /^[[:space:]]*[{]GPIO_6,/ {
                    print "    {GPIO_5, GPIO_SECOND_FUNC_ENABLE, GPIO_DEV_QSPI1_IO1, GPIO_IO_DISABLE, GPIO_PULL_DISABLE, GPIO_INT_DISABLE, GPIO_INT_TYPE_LOW_LEVEL, GPIO_LOW_POWER_DISCARD_IO_STATUS, GPIO_DRIVER_CAPACITY_0, GPIO_INIT_ENABLE, GPIO_TIME_SHARING_MULTIPLEX_ENABLE}," "\\"
                }
                { print }
            ' "$gpio_config" > "$gpio_config.tmp"
            grep -Fq 'GPIO_5, GPIO_SECOND_FUNC_ENABLE, GPIO_DEV_QSPI1_IO1' "$gpio_config.tmp"
            mv -- "$gpio_config.tmp" "$gpio_config"
        fi
    fi
    sync_file "$TASK_ROOT/code/patches/lcd_qspi_st77916.c" "$SDK_ROOT/ap/components/bk_peripheral/src/lcd/qspi/lcd_qspi_st77916.c"
    sync_file "$TASK_ROOT/code/patches/lv_port_disp_v9.c" "$SDK_ROOT/ap/components/lvgl/lvgl_v9/porting/lv_port_disp.c"
    sync_file "$TASK_ROOT/code/patches/lv_conf_v9.h" "$SDK_ROOT/ap/components/lvgl/lvgl_v9/lv_conf.h"
    sync_file "$TASK_ROOT/code/patches/bk_display_qspi_ctlr.c" "$SDK_ROOT/ap/components/bk_display/src/qspi/bk_display_qspi_ctlr.c"
    sync_file "$TASK_ROOT/code/patches/lcd_qspi_driver.c" "$SDK_ROOT/ap/middleware/driver/lcd/lcd_qspi_driver.c"
    sync_file "$TASK_ROOT/code/patches/lv_dma2d_copy.c" "$SDK_ROOT/ap/components/lvgl/common/copy_method/lv_dma2d_copy.c"
    vendor_src="$SDK_ROOT/ap/components/lvgl/common/lv_vendor.c"
    vendor_patch="$TASK_ROOT/code/patches/lv_vendor_core0.patch"
    if ! patch --dry-run --silent --force --reverse "$vendor_src" "$vendor_patch" >/dev/null 2>&1; then
        patch --batch --forward "$vendor_src" "$vendor_patch"
    fi
    grep -Fq 'rtos_core0_create_thread(&g_disp_thread_handle,' "$vendor_src"
fi
if [[ "${BK7258_SERIAL_BRIDGE:-0}" == 1 ]]; then
    [[ "$PROJ" == bk7258_bms_nor_install && "$BK7258_THEME" == kaifeng_nor ]] || exit 1
    src="$TASK_ROOT/code/projects/wb5e_lvgl/ap/whole_ota"
    sync_file "$src/serial_bridge.c" "$project_dir/ap/ap_main.c"
    for file in layout.h u2_retry.h serial_stage.h; do
        sync_file "$src/$file" "$project_dir/ap/$file"
    done
    printf '\ntarget_compile_definitions(${COMPONENT_LIB} PRIVATE WHOLE_OTA)\n' >> "$project_dir/ap/CMakeLists.txt"
    python3 -B -c 'import sys; from pathlib import Path; sys.path.insert(0,sys.argv[1]); from whole_ota import partitions; partitions(Path(sys.argv[2]))' "$TASK_ROOT/code/scripts" "$project_dir"
    BK7258_THEME=serial_bridge
elif [[ "${BK7258_THEME:-}" == kaifeng_nor ]]; then
    args=()
    if [[ "${BK7258_U2_ART:-0}" == 1 ]]; then
        args+=(--u2-art)
        # puff builds its Huffman tables on the caller's stack during boot.
        cfg="$project_dir/ap/config/bk7258_ap/config"
        sed -i 's/^CONFIG_APP_MAIN_TASK_STACK_SIZE=4096$/CONFIG_APP_MAIN_TASK_STACK_SIZE=8192/' "$cfg"
        grep -qx 'CONFIG_APP_MAIN_TASK_STACK_SIZE=8192' "$cfg"
        puff="$SDK_ROOT/ap/components/bk_thirdparty/zlib/zlib_v1_3_1/contrib/puff"
        sync_file "$puff/puff.c" "$project_dir/ap/u2_puff.c"
        sync_file "$puff/puff.h" "$project_dir/ap/puff.h"
        echo 'set(starry_u2_art ON)' >> "$project_dir/ap/pcb1_2.cmake"
    fi
    if [[ -n "${BK7258_PROJECT_THEME:-}" ]]; then
        [[ "$native" == 0 && "$round_pages" == 5 && -n "${BK7258_NOR_OUTPUT:-}" ]] || exit 1
        args+=(--project "$BK7258_PROJECT_THEME")
    fi
    if [[ "$PROJ" == bk7258_bms_nor_install ]]; then
        args+=(--installer)
        sync_file "$TASK_ROOT/code/projects/$PROJ/ap/kaifeng_install.c" "$project_dir/ap/ap_main.c"
    elif [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]]; then
        printf 'set(dashboard_kaifeng ON)\nset(dashboard_kaifeng_nor ON)\n' >> "$project_dir/ap/pcb1_2.cmake"
    else
        echo "Kaifeng NOR requires PCB1_2 or the asset installer"; exit 1
    fi
    if [[ "$round_pages" == 5 && "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]]; then
        # This project config is restored from the source tree on every build.
        printf 'set(dashboard_round_id %s)\nset(dashboard_starry_five ON)\n' "$BK7258_ROUND_ID" >> "$project_dir/ap/pcb1_2.cmake"
        sed -i 's/^# CONFIG_PWM is not set$/CONFIG_PWM=y/' "$project_dir/ap/config/bk7258_ap/config"
        grep -qx 'CONFIG_PWM=y' "$project_dir/ap/config/bk7258_ap/config"
    fi
    nor_image="$TASK_ROOT/firmware/kaifeng_nor.bin"
    if [[ -n "${BK7258_ROUND_ID:-}" ]]; then
        nor_image="${BK7258_NOR_OUTPUT:-$TASK_ROOT/firmware/round66/$BK7258_ROUND_ID/u2.bin}"
        python3 "$TASK_ROOT/code/scripts/pack_round66.py" "$BK7258_ROUND_ID" \
            "$nor_image" "$project_dir/ap" "${args[@]}"
    else
        python3 "$TASK_ROOT/code/scripts/pack_kaifeng_nor.py" "$TASK_ROOT/doc/bk7258-kaifeng-20261214" \
            "$nor_image" "$project_dir/ap" "${args[@]}"
    fi
elif [[ "${BK7258_THEME:-}" == fuchun ]]; then
    [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]] || { echo 'Fuchun requires the PCB1_2 NOR project'; exit 1; }
    sync_file "$TASK_ROOT/doc/bk7258-fuchun-20261214/fuchun_assets.inc" "$project_dir/ap/fuchun_assets.inc"
    printf 'set(dashboard_fuchun ON)\n' >> "$project_dir/ap/pcb1_2.cmake"
elif [[ "${BK7258_THEME:-}" == kaifeng ]]; then
    [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]] || { echo 'Kaifeng requires PCB1_2 NOR'; exit 1; }
    sync_file "$TASK_ROOT/doc/bk7258-kaifeng-20261214/kaifeng_assets.inc" "$project_dir/ap/kaifeng_assets.inc"
    sync_file "$TASK_ROOT/doc/bk7258-kaifeng-20261214/kaifeng_terrain.inc" "$project_dir/ap/kaifeng_terrain.inc"
    printf 'set(dashboard_kaifeng ON)\n' >> "$project_dir/ap/pcb1_2.cmake"
elif [[ "${BK7258_THEME:-}" == starry ]]; then
    python3 "$TASK_ROOT/code/scripts/pack_starry.py" "$PROJ" "$project_dir/ap"
    if [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]]; then
        printf 'set(dashboard_starry ON)\n' >> "$project_dir/ap/pcb1_2.cmake"
    fi
fi
cd -- "$SDK_ROOT"
# The SDK omits ram_regions.h from the generated linker script dependencies.
# Regenerate both scripts on this target, including when switching themes.
if [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor ]]; then
    for cpu in bk7258 bk7258_ap; do
        rm -f -- "build/bk7258/$PROJ/$cpu/armino/$cpu/${cpu}_out.ld"
    done
fi
echo ">>> building PROJECT=$PROJ"
make bk7258 PROJECT=$PROJ
if [[ "$source_proj" == wb5e_lvgl ]]; then
    python3 "$TASK_ROOT/code/scripts/device_links.py" verify "build/bk7258/$PROJ/bk7258_ap" "$links"
fi
if [[ "${BK7258_THEME:-}" == kaifeng_nor ]]; then
    python3 - "$PROJ" "$nor_image" "${psram_mib:-}" "$native" "$TASK_ROOT" <<'PY'
from pathlib import Path
import re
import sys
project, filename, mib, native, root_dir = sys.argv[1:]
image = Path(filename).read_bytes()
elf = Path("build/bk7258", project, "bk7258_ap/app.elf").read_bytes()
installer = project == "bk7258_bms_nor_install"
if native=="1":
    import json
    catalog=json.loads((Path(root_dir)/"code/tools/theme_compiler/native_catalog.json").read_text())
    if any(bytes.fromhex(row["sha256"]) not in elf for row in catalog) or image in elf:
        sys.exit("Missing native catalog or embedded installer, refusing export")
elif image[:32] not in elf or elf.count(image) != int(installer):
    sys.exit("Kaifeng U2 image and linked firmware disagree, refusing export")
if not installer:
    # Both cores must move together. Check actual linker maps, including
    # incremental builds switching back to 8 MiB, before copying all-app.bin.
    root = Path("build/bk7258", project)
    def region(cpu, name):
        text = (root / cpu / "app.map").read_text(errors="replace")
        m = re.search(rf"^{name} +0x([0-9a-fA-F]+) +0x([0-9a-fA-F]+)", text, re.M)
        if not m:
            sys.exit(f"Missing {cpu} {name} in linker map")
        return tuple(int(value, 16) for value in m.groups())
    extra = 0x600000 if mib == "16" else 0
    heap_size = 0x2a0000 if mib == "16" else 0xa0000
    end = 0x60000000 + int(mib) * 1024**2
    if (region("bk7258_ap", "PSRAM_SLAB_DISPLAY") != (0x60190000, 0x570000 + extra)
            or region("bk7258", "PSRAM_HEAP") != (0x60700000 + extra, 0x20000)
            or region("bk7258_ap", "PSRAM_HEAP") != (0x60720000 + extra, heap_size)
            or region("bk7258_ap", "PSRAM_SECTION") != (end - 0x40000, 0x40000)):
        sys.exit(f"CP/AP maps disagree with {mib} MiB PSRAM layout, refusing export")
    print(f">>> PSRAM verified: {mib} MiB, CP + AP")
PY
fi
# Incremental SDK builds can reuse a stale configuration after switching themes.
# Validate the actual linked objects before publishing a Kaifeng application.
if [[ "$source_proj" == wb5e_lvgl && ( "${BK7258_THEME:-}" == kaifeng_nor || "${BK7258_THEME:-}" == kaifeng ) ]]; then
    ap_build="build/bk7258/$PROJ/bk7258_ap"
    if [[ "$PROJ" == wb5e_lvgl_pcb1_2_bms_nor && "$BK7258_THEME" == kaifeng_nor ]]; then
        cp_symbols=$(nm "build/bk7258/$PROJ/bk7258/app.elf")
        if [[ "$psram_mhz" == 160 ]]; then
            grep -q ' T __wrap_psram_hal_set_default_clk$' <<< "$cp_symbols" || { echo "Missing CP PSRAM clock override"; exit 1; }
        elif grep -q ' __wrap_psram_hal_set_default_clk$' <<< "$cp_symbols"; then
            echo "Unexpected CP PSRAM clock override"; exit 1
        fi
        echo ">>> CP PSRAM clock target: $psram_mhz MHz"
    fi
    objects=$(ar t "$ap_build/armino/ap/libap.a")
    symbols=$(nm "$ap_build/app.elf")
    required=kf_art
    if [[ "$BK7258_THEME" == kaifeng_nor ]]; then required=kf_boot_read; fi
    if [[ "$native" == 1 ]]; then
        grep -q ' native_boot$' <<< "$symbols" || { echo "Missing native loader"; exit 1; }
    elif grep -q ' native_boot$' <<< "$symbols"; then
        echo "Native loader leaked into a legacy build"; exit 1
    fi
    if [[ "$web" == 1 ]]; then
        grep -q ' theme_wifi_request$' <<< "$symbols" || { echo "Missing theme HTTP service"; exit 1; }
    elif grep -q ' theme_wifi_request$' <<< "$symbols"; then
        echo "Unexpected HTTP service in standard build"; exit 1
    fi
    device=bms_ble_offline.c.obj
    if [[ "$links" == ON ]]; then device=bms_ble.c.obj; fi
    if ! grep -q " $required$" <<< "$symbols" || ! grep -Fxq "$device" <<< "$objects" ||
       grep -Eq '^(hyperx_.*|dashboard_font_nor_assets|bms_bluetooth_font_nor|fuchun)\.c\.obj$' <<< "$objects"; then
        echo "Stale SDK build for $BK7258_THEME (device links: $links), refusing export" >&2
        exit 1
    fi
    if [[ "$BK7258_THEME" == kaifeng_nor && "${BK7258_ROUND_ID:-}" == 1 ]]; then
        grep -q ' starry_background$' <<< "$symbols" || { echo "Missing Starry renderer" >&2; exit 1; }
    elif grep -q ' starry_background$' <<< "$symbols"; then
        echo "Unexpected Starry renderer in another theme" >&2
        exit 1
    fi
    echo ">>> verified $BK7258_THEME ($required, $device)"
fi
mkdir -p -- "$(dirname -- "$firmware_output")"
cp -- "build/bk7258/$PROJ/package/all-app.bin" "$firmware_output"
echo ">>> OK: $firmware_output"
