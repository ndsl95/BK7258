# 01 星月夜 · 五页固件试用版

## Scene21 主干预览

[首页静帧](scene21-home.png) · [显示设置](scene21-settings.png) · [实板基准与资源构建](../../performance/starry-night/scene21.md)

![Scene21 主仪表，LVGL 主机模拟](scene21.webp)

主机按 44 ms 间隔采样 96 帧，模拟车速从 75 km/h 降到 35 km/h 再回升。预览按固定时间步合成，实板帧率见基准记录。复用已校验的 Scene21 资源，在配置好 SDK 的仓库根目录运行以下命令。

```bash
ROUND_HOST_ID=1 SCENE21_PREVIEW="$PWD/build/scene21-preview" bash doc/round66/host.sh --check
python3 doc/starry-five/firmware/frames.py build/scene21-preview --scene21
```

项目首页首图单独使用 [2 倍速预览](scene21-2x.webp)。模拟车速从 0 加速到 120 km/h，再减速至 0，循环播放，星月特效在 120 km/h 达到最大。每帧播放 22 ms，一轮 2.112 秒。以下命令只更新首图，保留五页操作示例和固件默认设置。

```bash
ROUND_HOST_ID=1 SCENE21_HERO=1 SCENE21_PREVIEW="$PWD/build/scene21-hero" bash doc/round66/host.sh --check
python3 doc/starry-five/firmware/frames.py build/scene21-hero --scene21-hero
```

## 五页流动星空预发布版

以下安装包和配图保留发布时的效果。

旧包已下架 · [安装步骤](../../releases/flashing.md#星月夜五页版) · [五页层级图](../overview.png) · [连接流程](../connections.png) · [下载交互设计稿](../index.html?raw=true) · [实际绘制帧](overview.png) · [异常和确认状态](more.png) · [启动动画](startup.png) · [首页动图](1.png) · [驻车动图](attitude.png)

仅用于 PCB1_2、ST77916 360 × 360、16 MiB PSRAM 和 8 MiB U2。一个固件只包含星月夜。五页预发布包已编入设备连接模块，公开源码默认使用离线接口。尚未上板或实车验证。

## 本分支的全星空开发版

[星月夜模块](../../../code/projects/wb5e_lvgl/ap/themes/001-starry-night/)使用独立的 RGB565 绘制代码。原画的天空纹理随车速流动，右上月亮与光晕缩为原来的 75%，山脊有冷光，窗户与墙面有暖光。电压与电流分色，去掉下划线。动图为模拟数据。

![全星空开发版](full-sky.gif)

[编译和主机验证](../../../code/README.md)。重构前的开发固件在 16 MiB U2 的样板上通过启动及双向翻页检查。本分支重新编译的镜像未上板。下文的历史动图和发布包保留原版效果。

## 流动星空与村庄光影

| 交互稿 · 只看星空 | 固件 · LVGL 主机模拟 |
| :---: | :---: |
| ![四颗星和两处反向旋转的云](../sky.png) | ![五页版动态仪表](1.png) |

左侧四颗星随车速放大，左下卷云逆时针旋转，右下卷云顺时针旋转。天空的蓝色笔触沿 12 条曲线流动。山坡上的 7 组笔触更淡，云影依次掠过村庄的 18 个局部区域，房屋和教堂尖塔保持固定。[查看村庄局部放大动图](../village.png)。

匀速时保持流动，停车或车速数据丢失时恢复静态。动效沿用「显示设置 → 日轮满幅车速」，默认 75 km/h 达到最大变化，刻度仍为 0–160 km/h。

在交互稿点击「只看星空」，拖动车速滑块可固定速度。点击「显示仪表」检查三位数和灯光状态。两列分别用浏览器画布和固件 RGB565 绘制，细节略有差异。[查看五页操作动图](../walkthrough.png)。

## 怎样操作

![按一级、二级、三级排列的 LVGL 模拟画面](overview.png)

正转向右，反转向左，首尾循环。屏幕左滑等同正转，右滑等同反转。**在任意页按住滚轮或屏幕满 0.7 秒再松开，放弃未保存调整并回首页。**

| 一级页 | 短按 | 后续操作 |
| --- | --- | --- |
| 01 主仪表 | 直达设置选择 | 点左下控制器或右下保护板图标直达连接页，返回时回主仪表 |
| 02 电芯详情 | 有数据时留在总览，无数据时进入保护板连接 | 最多 32 串同屏，标出最低与最高值。取消单串详情 |
| 03 车辆状态 | 查看故障详情 | 再短按回车辆状态 |
| 04 驻车状态 | 打开姿态校准，默认取消 | 车辆静置后转一格选确认归零，再短按。检测到行驶、采样无效或不稳定时无法确认 |
| 05 设置菜单 | 开始选择 | 转动定位，短按进入。选「退出选择」恢复一级翻页 |

| 二级菜单 | 三级或操作 |
| --- | --- |
| 显示设置 | 首页读数选电压或剩余电量。亮度每格 5%，范围 10–100%，默认 85%。日轮满幅车速每格 5 km/h，范围 30–140，默认 75，只影响画面。短按保存，点取消放弃调整 |
| 设备管理 | 保护板连接、控制器连接。搜索、翻页、绑定、解绑、重试在连接页内完成。绑定和解绑先选中确认项再短按 |
| 系统信息 | 只读，短按返回 |

## 搜索与选择设备

两种设备分别从自己的连接页进入搜索。下图来自流动星空版的 LVGL 主机模拟，名称、地址尾号和信号强度均为示例。

每页最多 4 台，下拉看下一页，上滑回上一页。也可点底部「上页」「下页」。转动滚轮逐台选择，跨页时自动翻页。从绑定确认返回时保留原页和焦点。

[查看两种设备的前两页](lists.png) · [保护板第 3 页](frames/591.png)

| 保护板 · 搜索中 | 选择保护板 | 确认绑定 |
| :---: | :---: | :---: |
| ![搜索保护板](frames/571.png) | ![选择 ANT 03](frames/541.png) | ![确认绑定 ANT 03](frames/551.png) |
| **控制器 · 搜索中** | **选择控制器** | **确认绑定** |
| ![搜索控制器](frames/572.png) | ![选择 FD 05](frames/542.png) | ![确认绑定 FD 05](frames/552.png) |

搜索完成后自动显示列表，转动滚轮选择设备，短按进入确认。确认页默认选中返回，转动选中「确认绑定」后再短按。返回列表时可重选设备。长按 0.7 秒后松开回主仪表。

## 镜像与验证

[流动星空版校验清单](../../../releases/StarryNight/20261218-flow/SHA256SUMS)对应 2026-12-18 发布的 ZIP 和包内文件。已从 GitHub 下载并逐项核对 SHA-256。[上一版校验清单](../../../releases/StarryNight/20261217-five/SHA256SUMS)仅适用于 12 月 17 日的五页包。

本地流动星空版输出位于 `firmware/starry-five/flow/BK7258-PCB1_2-001-StarryNight-5-Flow.zip`，使用同目录的 SHA256SUMS。按包内 README 和 SHA256SUMS 操作，先备份主控与 U2。复用星月夜八页日轮版安装器，U2 资源逐字节相同，载荷 CRC32 为 `501eb7a2`。核实设备已有相同资源后可只更新运行镜像。新中文字符随运行固件存放。旧六页版安装脚本不适用。

- SDK 独立编译运行镜像，检查分区上限、安装器、主题头、分段 CRC、图标和新菜单文本。保留内部屏幕 ID，一级页对应 `dash_page` 的 1、2、5、7、6。
- LVGL 主机测试覆盖双向循环、焦点、返回、长按分支、触摸坐标、保存与取消、设备操作、故障与校准保护。输入从事件分发层注入。43～108 号原主机测试另行通过。
- U10 模拟测试验证重新载入、越界拒绝、坏记录回退与已有数据保护。亮度保存在 0x55 的 0x40 / 0x50，无法写入时只在本次生效。
- 实板待测项目包括滚轮和触摸时序、P24 背光 PWM 亮度和取消恢复、断电重启、真机蓝牙配对、行驶保护及静置归零。

## 复现

从仓库根目录按[编译说明](../../releases/flashing.md)准备 SDK。改动中文文案后用带 Playwright 和 Edge 的 Node 环境运行 `node doc/starry-five/firmware/glyphs.cjs`。以下命令还需要 Pillow、C 编译器、Node.js 和 sharp。打包脚本使用 Python 断言，请保留断言。

```bash
export BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16
node doc/starry-five/build.cjs  # 根据 flow.cjs 同步生成交互稿和固件所用的 themes/001-starry-night/generated/flow.inc
out=firmware/starry-five/flow
mkdir -p "$out" firmware/round66/1
for p in bk7258_bms_nor_install wb5e_lvgl_pcb1_2_bms_nor; do
  BK7258_FIRMWARE_OUTPUT="$PWD/$out/$p.bin" bash code/scripts/build.sh "$p"
done
cp firmware/round66/1/u2.bin "$out/"
python3 doc/starry-five/firmware/prefs.py
ROUND_HOST_ID=1 bash doc/round66/host.sh
node doc/starry-20261217/motion.cjs doc/starry-five/firmware
ROUND_HOST_ID=1 ROUND_FRAME_DIR="$PWD/$out" bash doc/round66-motion/render.sh 1
ROUND_FRAME_DIR="$out" ROUND_APNG_DIR=doc/starry-five/firmware node doc/round66-motion/export.cjs 1
node doc/starry-five/check.cjs --motion
python3 doc/starry-five/firmware/package.py
```
