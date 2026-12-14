# BK7258 自由布局版 · 2026-12-14

[下载离线图鉴](index.html?raw=true) · [40 套首页](overview.jpg) · [原稿、居中版、自由布局版对照](compare.jpg) · [随速动效](../bk7258-motion-gallery-20261214/README.md)

根据原图鉴构图重新排布车速数字、单位、车辆信号、电气读数与刻度。部分经典圆表保留居中数字及 0–160 刻度，名画主题按原作选取偏置表盘、桥拱、斜线或波浪。01 星月夜为设计预览。32 富春山居图、40 凯风快晴不在本版内。

用浏览器打开下载的图鉴，选择主题后切换七个页面。点「保存 PNG」可导出当前页面。

与上一版逐文件比较确认 40 张首页有变化，240 张其余页面 PNG 保持一致。使用浏览器 Canvas 和模拟数据，未移植固件或上板验证。

用 Node.js、Playwright、Edge 及 sharp 运行 `node build.cjs` 构建图鉴并执行交互与边界检查。首页布局见 dials.js。运行 `node inspect.cjs` 和 `node overlap.cjs` 检查三位数、告警、长读数与刻度相交情况，生成三位数预览 stress.jpg。`node gallery.cjs` 生成分组图，`python pack.py` 校验尺寸和打包全套 PNG。
