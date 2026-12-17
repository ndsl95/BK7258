# 43～108 号动态首页

[下载独立预发布固件](../releases/round66.md) · [浏览全部 66 套](../../README.md#新增主题) · [下载离线预览页](../showcase/round66/index.html?raw=true) · [查看原版静态图鉴](../showcase/round66/README.md)

每张动图为 360 × 360 的透明 APNG。每 4 秒循环一次，按每秒 18 帧采样。首帧保留行驶中的车速，方便静态查看。读数来自 LVGL 主机模拟。66 套运行固件均已接入随速动效和[主题状态图标](../showcase/round66/README.md#状态图标)。实际运行时按车速和灯光信号绘制，实板帧率待测。

| 72 钱江 | 75 宝马摩托 | 77 阿普利亚 |
| :---: | :---: | :---: |
| ![钱江折线刻度带](../showcase/round66/home/72.png) | ![宝马摩托水平刻度带](../showcase/round66/home/75.png) | ![阿普利亚对称弧形刻度带](../showcase/round66/home/77.png) |

## 画面与读数

- [53 套专属车速指针](../showcase/round66/README.md#车速指针)随真实刻度移动。车速表针按位置转向，图案保持正立。61 号宝马沿用双色横标。

- 车系从零速扫到各自量程上限，其他主题最高演示到 110 km/h。车速数字、刻度、指针和色块取同一读数。模拟控制器固定报告 2，电流在减速时变成负值，左转向灯独立闪烁。
- 摩托车沿整条刻度带填色。宝马摩托从左下方升到水平段，阿普利亚的弧顶对应 80 km/h。川崎沿内圈逐格点亮，春风左右同步上升。
- 背景效果默认在 75 km/h 达到满幅。车速继续上升时数字和仪表继续更新。减速时花瓣、涟漪和高光逐渐消退。
- 离线页打开后默认播放动态首页。点击仪表可保存动图，选择「原版静帧」可对照原先的刻度和布局。若浏览器显示 HTML 源码，请将链接另存为 HTML 文件后打开。

## 生成与核对

指针图案由 `node code/scripts/round66_pointers.cjs` 生成。修改图案后用 `python3 doc/round66-pointers/check_edges.py` 逐个整数车速检查圆边，再编译、渲染。每套运行固件只嵌入本主题的 `pointer.rgb`，U2 背景不变。完成主机模拟后用 `node doc/round66-pointers/proof.cjs` 从同一车速的首页生成局部放大图。

渲染脚本用 [LVGL 主机测试](../round66/host.sh) 和每套主题的 U2 数据运行[仪表代码](../../code/projects/wb5e_lvgl/ap/round66.h)。离线页保留原版 WebP 以供对照。

已配置 SDK 后，在仓库根目录导出 `BK7258_SDK_ROOT` 和 `BK7258_PSRAM_MIB=16`。以下命令使用已纳入仓库的图标和刻度资源。需要重绘图标时先用 Node.js 和 sharp 运行 `node code/scripts/round66_signals.cjs`。公开构建默认使用离线接口，设备协议源码不随仓库提供。

```bash
python3 code/scripts/build_round66.py bk7258_bms_nor_install
python3 code/scripts/build_round66.py wb5e_lvgl_pcb1_2_bms_nor
bash doc/round66/host.sh
```

在仓库根目录的 WSL 环境运行 `bash doc/round66-motion/render.sh`。用 Node.js 22.2 以上版本和 sharp 运行 `node doc/round66-motion/export.cjs`。这两条命令末尾都可加空格分隔的主题编号，例如 `72 75 77`。临时 RGB565 帧仅用于编码。两步可以共用环境变量 `ROUND_FRAME_DIR` 指向单独的帧目录。

运行 `node doc/round66-motion/pack.cjs` 同步离线预览。用 Pillow 运行 `python3 doc/round66-motion/check.py` 检查时长、循环、透明边角和首尾衔接。用 Playwright、Edge 和 sharp 运行 `node doc/round66-motion/check.cjs` 验证 README 引用、浏览器播放、窄屏布局和下载内容。
