# 星月夜 · BK7258 圆屏主题

这里保留旧六页版及其上板记录。[五页版与动态预览](../starry-five/firmware/README.md)使用独立资源和新版安装器。

[离线交互预览](preview.html) · [美术源文件](painting.webp)

本目录保存 360×360 主题预览和固件图层，部署见[单主题烧录记录](../bk7258-starry-deploy-20261212/README.md)。浏览器使用模拟数据，各页展示独立示例。首页沿用参考图的 76.2 V，电芯页用 32 节样例合计 105.25 V，两者不代表同一组电池。蓝牙搜索、绑定和设置保存仅展示样式。

## 图层和接入

- [画作](painting.webp) 取自 Vincent van Gogh 的 [The Starry Night，Wikimedia Commons](https://commons.wikimedia.org/wiki/File:Starry_Night.webp)。按圆形视区调整构图，将月亮放在 100 与 120 之间，深色面板承托文字。
- 首页沿用仪表中心 (177,170)、起角 150°、每 km/h 1.5°。复用原包数字的透明度。layers 下有 360×360 底图、314×314 亮弧和 10 个数字。指针、挡位、灯光、连接和电量由界面动态绘制。
- 电芯页保留现有四列八行槽位，最低和最高项用颜色和编号区分。LINK / OFF 表示遥测状态。
- 其余四页共用 油画表圈，另有原始 shared.i8（1024 字节 BGRA 色表加 360×360 索引）。运行固件将此图编入 AP 并由四页共享。
- [校验结果](nor/verification.json) 记录原项目脚本打包后的整包长度及载荷 CRC32，并校验了每 512 字节的累计 CRC。首页包 543552 字节，电芯包 130656 字节，分别与现有文件等长。两包使用原资源地址，不能作为与原主题并存的独立槽位。
- **图片与应用须配套。** 按[刷写说明](../bk7258-starry-deploy-20261212/README.md)生成并使用星月夜整包替换当前主题。实屏排版与字体以 LVGL 渲染为准。

## 复现

在本目录下运行 Node.js 24，需能解析 playwright 和 sharp，安装 Edge，设置 PYTHON 为 Python 3 路径。首次构建主题时，code/scripts/build.sh 会在 firmware 目录生成用于提取数字字形的 hyperx_dashboard_assets.bin。仓库已经包含编译所需的主题资源，无需先运行预览脚本。成品 preview.html 自包含，可直接离线打开。

仓库保留画作、渲染脚本和固件构建所需的打包数据。下列第一条命令可在本目录及 layers 下重新生成 21 张预览和中间 PNG，包括 overview.png 和六个单页。只有需要重新打包固件图层时才运行第二条命令。

```powershell
node build.cjs
node pack.cjs
```

[渲染代码](theme.js) 控制图层与布局。[预览模板](preview.template.html) 提供车速、电量模式、控制器在线与 BMS 在线开关。左侧为闪电芯片，右侧为固定三芯电池组，图标不表示 SOC。构建时会检查四种连接组合、车速、电量模式以及 375 像素宽度下的页面布局。
