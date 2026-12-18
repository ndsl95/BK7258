# 完整主题工坊与黑白基础仪表

[主题编译器](../../code/tools/theme_compiler/README.md) · [原画与五页交互](../skills/round-dashboard-ui/SKILL.md) · [旧版轻量背景](README.md)

## 在电脑上挑选

解压完整工坊，保留 index.html、preview 目录和同级主题包。打开 index.html，↑ ↓ 选主题，← → 换页，也可按名称或编号搜索。69 套可导出，39 套只保留原设计动图。黑白基础仪表常驻固件，无需主题包。工坊显示模拟数据，动图播放速度不代表实板帧率。001 动图来自 Scene21 合成预览，静帧使用基础绘制路径。

包内保存底图、字形、开机图、指示灯、指针及适用的速度条和动画数据。布局和绘制逻辑由固件按编号选择。032 和 040 使用各自的叶片刻度、熔岩等逻辑，043 起的历史主题保留首页，其他页面适配五页导航。新增布局或修改基础素材需要复核并重建固件中的目录。工坊支持为已登记主题生成独立数字图，无法从一张成品截图还原动效。

## 生成速度数字

选中可安装主题，按 F 打开字体生成器。默认使用该主题的 nums.png。可给原字形重新配色、选择预设或载入本机 TTF、OTF、WOFF、WOFF2。字体文件留在本机。请使用有权分发字形的字体，检查 0–9、停车、68 和 138 km/h 的对比度与间距。Esc 返回。导出的 PNG 可用于美术迭代，安装需使用完整 .bktheme 文件。

生成器输出 820 × 100 横排数字图，单字 82 × 100，透明索引 0，15 个 RGB565 色。共用 number() 的其他大读数也会变化。小号文字与黑白基础仪表独立。预览用隐藏数字的固件帧作底，实际以板上显示为准。

原包标志为 0。自定义包标志为 1，载荷长度包含末尾 41,064 字节扩展，依次为数字数据 SHA-256、32 字节调色板、41,000 字节低半字节优先像素。原始载荷独立校验，扩展通过后仅覆盖 RAM 偏移 396672 起的 41,032 字节。扩展摘要用于检错，不证明字体来源。需配套新版固件。用 ROUND_HOST_ID=1 bash doc/round66/host.sh --native "$PWD/build/custom.bktheme" "$PWD/build/custom.raw" 可复核自定义包。

## 在仪表上切换

仅适用于 360 × 360、16 MiB PSRAM、16 MiB U2 和配套 BKN2 试验固件。公开构建使用离线接口。未完成实板热点、写入、断电、复位和性能验证。

1. 停车后进入设置菜单 → 显示设置 → WiFi。手机连屏幕所示热点，打开 http://192.168.10.1/ 。
2. 手机选择电脑导出的 .bktheme，核对名称和底图，填入仪表上的六位码并确认。保持供电直到完成。手机仅预览底图。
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
python3 -B code/tools/theme_compiler/native_gallery.py build/native
python3 -B code/tests/audit_u2.py
python3 -B code/tools/theme_compiler/native_pack.py --sdk build
cc -std=c11 -Wall -Wextra -Werror -O2 -Ibuild -Icode/projects/wb5e_lvgl/ap -Icode/projects/wb5e_lvgl/ap/theme_engine code/tests/theme_native.c -lcrypto -o build/testnative
build/testnative build/native/*.bktheme
BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 BK7258_DUAL_PLAYER=1 BK7258_THEME_NATIVE=1 BK7258_FIRMWARE_OUTPUT="$PWD/build/theme-native.bin" bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

主机测试每套输出 36 帧 RGB565，032、040 另编原版对照并逐字节比较。发布离线工坊只需 build/native 下的 index.html、catalog.json、preview/ 和 *.bktheme。frames/ 仅用于回归。
