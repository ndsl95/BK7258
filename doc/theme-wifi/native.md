# 多主题固件与 WiFi 资源切换

[原生 C 工程](../../themes/README.md) · [Agent 开发步骤](../../code/tools/theme_compiler/AGENT.md) · [工坊](../../code/tools/theme_compiler/theme.html)

创建新主题请使用原生 C 工程。这里的可选多主题固件只切换已编入应用的 69 套原生绘制代码与登记资源。新 C 工程的 installer.bin、app.bin 和 u2.bin 不可用作 HTTP 上传包。照片、数字和自定义布局扩展已移除。已安装这些扩展的实验板升级后会进入内置黑白主题，需重新上传受支持的完整原包。请保留旧镜像与资源。

## 在仪表上切换

仅适用于 360 × 360、16 MiB PSRAM、16 MiB U2 和配套 BKN2 试验固件。公开构建使用离线接口。未完成实板热点、写入、断电、复位和性能验证。

1. 停车后进入设置菜单 → 显示设置 → WiFi。手机连屏幕所示热点，打开 http://192.168.10.1/ 。
2. 手机选择与固件配套的 .bktheme，核对名称和底图，填入仪表上的六位码并确认。保持供电直到完成。手机仅预览底图。
3. 固件先核对目录和长度，再清除旧提交头，按 4 KiB 写入并回读 SHA-256，最后提交新头。重启校验成功后切换。无有效包时进入内置黑白五页。网页恢复操作清除提交头，重启回到黑白。
4. 单槽不保留上一套彩色主题。开始擦写前拒绝的包不影响原主题。擦写开始后中断可能需要重新上传。旧 TAP1 与 BKN2 同用扩展名，互不兼容。

## U2 分区与旧板

| 范围（含首尾） | 用途 |
| --- | --- |
| 0x000000–0x0FFFFF | 保留 |
| 0x100000–0x100FFF | BKN2 归属标记 |
| 0x101000–0x101FFF | 提交头，前 64 字节有效 |
| 0x102000–0xEFFFFF | 14 MiB 减 8 KiB 的有效载荷 |
| 0xF00000–0xFFFFFF | 保留，可能包含旧轻量槽 |

BKN2 小端头依次为四字节标识、编号、载荷长度、速度条长度、基础资源长度、宽、高、标志（七个 uint32）、载荷 SHA-256。构建和设备共用 native_catalog.json。基础载荷摘要必须匹配固件目录。

设备只接管全空白中间区或已标记的分区。旧板先独立备份完整 U2 与配套固件，确认用途。以下工具只操作离线文件。只识别全空白、0x600000 处仓库 001 原始资源和 0x800000 处指定 Scene21 动画，其余非空数据需先逐项查清。不能将旧版固件配合新分区使用。

```sh
python3 -B code/tools/theme_compiler/audit_u2.py backup.bin
# 可选，生成新文件。省略 --theme 时生成黑白初始状态
python3 -B code/tools/theme_compiler/audit_u2.py backup.bin --output migrated.bin --theme build/native/001.bktheme
```

## 从仓库复现

在仓库根目录、已配置 SDK 和 LVGL 主机依赖的 Linux 环境执行。先按 [Scene21 基线](../performance/starry-night/scene21.md) 准备 build/themes/001-starry-night，参考 Pillow 12.3.0。生成包需要空的输出目录。摘要不同请检查资源和工具版本，不要自动覆盖白名单。

```sh
python3 -B code/tools/theme_compiler/native_pack.py
ROUND_HOST_ID=1 bash doc/round66/host.sh --native
python3 -B code/tests/audit_u2.py
python3 -B code/tools/theme_compiler/native_pack.py --sdk build
cc -std=c11 -Wall -Wextra -Werror -O2 -Ibuild -Icode/projects/wb5e_lvgl/ap -Icode/projects/wb5e_lvgl/ap/theme_engine code/tests/theme_native.c -lcrypto -o build/testnative
build/testnative build/native/*.bktheme
BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 BK7258_DUAL_PLAYER=1 BK7258_THEME_NATIVE=1 BK7258_FIRMWARE_OUTPUT="$PWD/build/theme-native.bin" bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

主机测试每套输出 36 帧 RGB565，032、040 另编原版对照并逐字节比较。
