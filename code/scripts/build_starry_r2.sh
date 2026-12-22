#!/usr/bin/env bash
# Local PCB1_2 build. Never opens a serial port or publishes files.
set -euo pipefail
umask 077
die() { echo "ERROR: $*" >&2; exit 1; }
[[ ( $# == 1 || $# == 2 ) && -n $1 ]] || die 'Usage: bash code/scripts/build_starry_r2.sh NEW_OUTPUT_DIRECTORY'
: "${BK7258_SDK_ROOT:?Set BK7258_SDK_ROOT to a dedicated bk_avdk_smp checkout}"
BK7258_SDK_ROOT=$(realpath -e -- "$BK7258_SDK_ROOT")
export BK7258_SDK_ROOT
root=$(cd "$(dirname "$0")/../.." && pwd -P)
O=$(realpath -m -- "$1")
[[ -f "$BK7258_SDK_ROOT/Makefile" && -d "$BK7258_SDK_ROOT/ap/middleware/soc/bk7258_ap" ]] || die 'Invalid SDK'
[[ "$O/" != "$root/"* && "$O/" != "$BK7258_SDK_ROOT/"* ]] || die 'Output must be outside both trees'
[[ ! -e $O && ! -L $1 ]] || die 'Choose a new output directory'
for tool in python3 node gcc cc make cmake ninja rsync patch sha256sum flock; do
    command -v "$tool" >/dev/null || die "Missing $tool"
done
python3 -c 'import PIL,numpy,sys; assert sys.version_info >= (3,10) and __debug__'
if [[ -n ${BK7258_OTA_KEY:-} ]]; then
    BK7258_OTA_KEY=$(realpath -e -- "$BK7258_OTA_KEY")
    [[ -f $BK7258_OTA_KEY && $(wc -c <"$BK7258_OTA_KEY") == 32 ]] || die 'Expected a 32-byte binary key'
fi
if [[ $# == 2 ]]; then project_dir=$(realpath -e -- "$2"); fi
cd "$root"
exec 9>"$BK7258_SDK_ROOT/.bk7258-r2.lock"
flock -n 9 || die 'Another R2 build is using this SDK'
mkdir -p -- "$(dirname "$O")"
mkdir "$O"
mkdir "$O/staging"
if [[ -z ${BK7258_OTA_KEY:-} ]]; then
    BK7258_OTA_KEY=$O/local.key
    head -c 32 /dev/urandom >"$BK7258_OTA_KEY"
fi
export BK7258_OTA_KEY BK7258_SCENE_DIR="$O/scene"
unset BK7258_SERIAL_BRIDGE BK7258_PROJECT_THEME BK7258_THEME_BENCH BK7258_THEME_HTTP BK7258_THEME_NATIVE BK7258_PSRAM_MHZ
BK7258_PROTOCOL_DIR=$(python3 code/scripts/device_links.py resolve)
export BK7258_PROTOCOL_DIR
backend=offline
if [[ -n "$BK7258_PROTOCOL_DIR" ]]; then backend=rust-low-stack; fi
echo "Application backend: $backend"
if [[ $# == 2 ]]; then export BK7258_PROJECT_THEME="$project_dir"; fi
export BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 BK7258_DUAL_PLAYER=1 BK7258_U2_ART=1
trap 'echo "Stopped at line $LINENO. Inspect $O before retrying in a new directory." >&2' ERR
P=wb5e_lvgl_pcb1_2_bms_nor
A=$BK7258_SDK_ROOT/build/bk7258/$P
bash code/tests/check.sh >"$O/pre.log" 2>&1 || { tail "$O/pre.log"; exit 1; }
python3 code/tests/u2_art.py
echo "Generating Scene21 in $BK7258_SCENE_DIR"
python3 -B code/tools/theme_compiler/compile_theme.py 1 --scene21 --output "$BK7258_SCENE_DIR" >"$O/scene.log" 2>&1 || { tail -20 "$O/scene.log"; exit 1; }
for mode in basic starry; do
 echo "Building $mode (log: $O/$mode.log)"
 export BK7258_WHOLE_OTA=$mode BK7258_FIRMWARE_OUTPUT=$O/$mode.bin BK7258_NOR_OUTPUT=$O/$mode.base
 bash code/scripts/build.sh "$P" >"$O/$mode.log" 2>&1 || { tail -25 "$O/$mode.log";exit 1; }
 grep -E '^FLASH|device links:|verified kaifeng' "$O/$mode.log"
 grep -Fxq ">>> verified device backend: $backend" "$O/$mode.log"
 cp "$A/package/app_pack.rbl" "$O/$mode.rbl"
 cp "$A/bk7258_ap/app.map" "$O/$mode.map"
 if [[ "$backend" == offline ]]; then
    ! grep -Eq '[(](bms_ble|binding_store)\.c\.obj' "$O/$mode.map" || exit 1
 fi
 cc -std=gnu11 -O2 -Wno-deprecated-declarations -Icode/projects/wb5e_lvgl/ap -I"$BK7258_SDK_ROOT/projects/$P/ap" code/tests/whole_http.c -lcrypto -o "$O/$mode-http"
done
cmp "$O/basic.base" "$O/starry.base"
F="$O/staging/StarryNight-v5-R2-Local-OTA.bin"
python3 code/scripts/whole_ota.py pack "$F" "$BK7258_OTA_KEY" "$BK7258_SCENE_DIR" "$O/starry.base" "$O/starry.rbl"
cc -std=c11 -O2 -Wno-deprecated-declarations -Icode/projects/wb5e_lvgl/ap code/tests/whole_ota.c -lcrypto -o "$O/check"
"$O/check" "$BK7258_OTA_KEY" "$F"
"$O/basic-http" "$F"
"$O/starry-http" "$F"
python3 - "$O" <<'PY'
import os,sys
from pathlib import Path
out=Path(sys.argv[1])
for mode in ('basic','starry'):
    image=(out/(mode+'.bin')).read_bytes()
    if not 0x165000 < len(image) <= 0x2fd000:
        raise ValueError('Unexpected image size')
    # Physical flash contains 32 data bytes followed by two CRC bytes.
    raw=image[0x165000:]
    app=b''.join(raw[i:i+32] for i in range(0,len(raw),34))
    marker=b'OTA_FACTORY_READY' if mode=='basic' else b'OTA_GUARD v5-R2'
    if any(x not in app for x in (marker,b'OTA 05 R2',b'OTA_U2 reads',Path(os.environ['BK7258_OTA_KEY']).read_bytes())):
        raise ValueError('Receiver identity or pairing mismatch')
    if mode=='basic':
        (out/'staging/Basic-v5-R2-Local-0x000000.bin').write_bytes(image.ljust(0x2fd000,b'\xff'))
PY
python3 -B code/scripts/theme_delivery.py "$O"
(cd "$O/staging"; sha256sum -c SHA256SUMS)
mv "$O/staging" "$O/ready"
echo "Local pair ready ($backend): $O/ready (no hardware flashed)"
