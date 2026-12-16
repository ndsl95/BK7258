# 43～108 号动态首页

[浏览全部 66 套](../../README.md#新增主题) · [下载离线预览页](../showcase/round66/index.html?raw=true) · [查看原版静态图鉴](../showcase/round66/README.md)

每张动图为 360 × 360 的透明 APNG。每 4 秒循环一次，按每秒 18 帧采样。首帧保留行驶中的车速，方便静态查看。读数来自 LVGL 主机模拟，以下动效只用于预览，尚未写入已编译的固件或在实板验证。

| 72 钱江 | 75 宝马摩托 | 77 阿普利亚 |
| :---: | :---: | :---: |
| ![钱江折线刻度带](../showcase/round66/home/72.png) | ![宝马摩托水平刻度带](../showcase/round66/home/75.png) | ![阿普利亚对称弧形刻度带](../showcase/round66/home/77.png) |

## 画面与读数

- 车系从零速扫到各自量程上限，其他主题最高演示到 110 km/h。车速数字、刻度、指针和色块取同一读数。模拟控制器固定报告 2，电流在减速时变成负值，左转向灯独立闪烁。
- 摩托车沿整条刻度带填色。宝马摩托从左下方升到水平段，阿普利亚的弧顶对应 80 km/h。川崎沿内圈逐格点亮，春风左右同步上升。
- 背景效果默认在 75 km/h 达到满幅。车速继续上升时数字和仪表继续更新。减速时花瓣、涟漪和高光逐渐消退。
- 离线页打开后默认播放动态首页。点击仪表可保存动图，选择「原版静帧」可对照原先的刻度和布局。若浏览器显示 HTML 源码，请将链接另存为 HTML 文件后打开。

## 生成与核对

项目本地的主机模拟依赖完整 LVGL 工程、`doc/round66/host.sh` 及每套主题的 U2 资源。公开仓库可直接查看所有 APNG 和离线页。渲染脚本在临时目录中载入预览绘制逻辑，保留原始资产与实机程序。

在仓库根目录的 WSL 环境运行 `bash doc/round66-motion/render.sh`。用 Node.js 22.2 以上版本和 sharp 运行 `node doc/round66-motion/export.cjs`。这两条命令末尾都可加空格分隔的主题编号，例如 `72 75 77`。临时 RGB565 帧仅用于编码。

运行 `node doc/round66-motion/pack.cjs` 同步离线预览。用 Pillow 运行 `python3 doc/round66-motion/check.py` 检查时长、循环、透明边角和首尾衔接。用 Playwright、Edge 和 sharp 运行 `node doc/round66-motion/check.cjs` 验证 README 引用、浏览器播放、窄屏布局和下载内容。
