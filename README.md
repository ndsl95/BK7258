# BK7258 电摩圆屏仪表

一块 1.8 英寸圆屏，一个滚轮。公开源码保留仪表界面、主题、驻车姿态和显示设置。
**开源范围**　蚂蚁 ANT 保护板和远驱 FarDriver 控制器的蓝牙连接及协议实现来自作者对官方 APK 的逆向分析，未随仓库公开。自制锂电池常用的 ANT、JK 保护板可查阅对应型号的公开协议。SIF 一线通可参考作者的 SIF 项目，或用逻辑分析仪核对信号。作者使用远驱 72530 采样，蓝德及原厂控制器的兼容性需按实物验证。

[上手](#快速上手) · [开发资料](#开发资料) · [Agent 入口](AGENTS.md) · [最新进展](#星月夜实板更新) · [星月夜十步优化](#星月夜十步优化) · [功能](#仪表页面) · [108 套主题](#主题图库) · [新增 66 套](#新增主题) · [下载固件](doc/releases/README.md) · [装配](#装配动画) · [固件](#固件与烧录) · [进度](#项目进度)

![三款圆屏仪表的 Blender 渲染，左起为星月夜、富春山居图、神奈川冲浪里](doc/showcase/images/cover.webp)

*中间的富春山居图由作者手动调整，左侧星月夜和右侧神奈川冲浪里由 AI 自动生成。整机为模型渲染，读数为模拟数据。*

## 星月夜实板更新

**2026-12-19 · 本轮优化收官。** 天空笔触全开，发屏 60.00 FPS，高速背景 59.97 FPS（含插值），动画细节更新 51.32 FPS。 PCB1_2 测速固件由 CPU0 以 50 Hz 模拟高速骑行。两分钟内发屏 7,210 次，背景重复 4 次。调整绘制顺序后，CPU2 单帧峰值从 22.94 降至 18.81 ms。城市模拟下发屏与背景均为 60.00 FPS。

<table>
<tr>
<td width="35%" align="center"><img src="doc/starry-five/firmware/scene21.webp" width="260" alt="星月夜主仪表随模拟车速减速再加速，月亮与星光连续缩放"><br><sub>Scene21 · LVGL 主机动画预览</sub></td>
<td valign="middle">

**主题更新**　天空沿原画笔触流动，一直延伸到指针外圈。月亮和四颗星随车速连续缩放，山脊、窗灯和墙面保留光流。底部电压、电流改用金蓝双色，去掉下划线。

**PSRAM 提频**　16 MiB 版默认从 120 MHz 提至 160 MHz，CPU 保持 480 MHz。背景目标从 45 FPS 提至 60 FPS。

**渲染顺序**　过去提前复制背景，有时会沿用上一帧。现在等到绘制仪表时再取最新完成的背景，按圆屏轮廓分段复制。CPU2 先画外圈和地面，再画天空与星星，CPU1 在上方画月亮的同时，DMA2D 继续复制下方背景，最后再叠加指针和读数。相比整屏复制，每帧少搬 14,112 个像素。

</td>
</tr>
</table>

| 高速骑行模拟 | PSRAM | 背景目标 | 实测背景 FPS |
|---|---:|---:|---:|
| 原版提前复制 | 120 MHz | 45 | 38.68 |
| 提高内存频率 | 160 MHz | 45 | 45.01 |
| 提高背景帧率上限 | 160 MHz | 60 | 51.55 |
| 取帧时同步复制整幅背景 | 160 MHz | 60 | 58.70 |
| 按圆屏轮廓分五段复制 | 160 MHz | 60 | 59.50 |
| 月亮交给 CPU1，与 DMA 并行 | 160 MHz | 60 | 60.00 |
| **外圈优先，降低慢帧耗时** | 160 MHz | 60 | **59.97** |

**为什么前景保留 60 FPS？** 月亮并行短测中，解除限帧后发屏达到 65.08 FPS，背景降至 58.69 FPS。保留限帧能让天空动画更连贯。表中各阶段来自不同构建，同一测速固件的分核对照见实测记录。

**主题工坊**　可浏览 [108 套主题](#主题图库)、[原生参考工程](themes/README.md) 和 [开发技能](doc/skills/README.md)。Agent 可按[主题开发指南](code/tools/theme_compiler/AGENT.md)创建、预览并编译原生主题，分别设计速度字体、页面布局和动效。

[五页预览](#星月夜) · [优化总结与复测方法](doc/performance/starry-night/scene21.md#本轮优化总结) · [三核复测记录](doc/performance/starry-night/data/scene21-bus-compare.txt) · [从源码构建](code/README.md)

**[下载星月夜 Scene21 固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-pcb1-2-20261220/BK7258-PCB1_2-001-StarryNight-Scene21-40.zip)** · [烧录说明](doc/releases/flashing.md#星月夜-scene21-回读版) · [预发布记录](https://github.com/ndsl95/BK7258/releases/tag/starry-scene21-pcb1-2-20261220)

> 仅星月夜做了专项优化，其他 107 套尚未优化。回读版需要 **16 MiB PSRAM 和 16 MiB U2**。主控与外置 NOR 需分别写入，未验证空白板完整恢复。

## 星月夜十步优化

最初全效果约 11 FPS。下表记录提频前的十个优化阶段。

在 Scene21 双核版，进入 **设置菜单 → 显示设置 → 天空笔触**，短按切换，断电记忆。默认开启。下方的**动画速度**可循环选 1X（默认）、1.5X、2X。速度越快，背景可能越不流畅。[40 槽缓存实测](doc/performance/starry-night/scene21.md#动画倍率与缓存扩容)中，高速 2X 天空局部更新从 48.36 提至 56.81 次/秒。早期测整幅画面，分核后分别测前景提交与背景交接。

| 步骤 | 改动 | 实机结果或取舍 |
|---|---|---|
| 1 | 去掉两团白云，沿原画推动笔触，补上山脉、窗灯和墙面反光 | 全效果 10.97 FPS，逐笔绘制约 21.69 ms |
| 2 | 分别关闭全域位移、试用 DMA 复制 | 关闭位移 13.22 FPS，仅换 DMA 11.51 FPS |
| 3 | 电脑预渲染，按 2×2 图块压缩动态区域 | 同组实时 11.69 → 预渲染 21.95 FPS |
| 4 | 首屏优先，先读各档首帧，再预读下一帧和相邻档 | 不必等整包读完才显示 |
| 5 | CPU1 绘制仪表，CPU2 生成纯背景 | 首轮前景 59.90、背景 29.95 FPS |
| 6 | 分离天空、月亮、星星，用连续缩放和滞回消除跨档跳变 | 保留不规则加减速下的缩放细节 |
| 7 | 用真实刻度遮罩补齐指针边缘，缓存外圈 16 个相位 | 外圈实时版 25.89 → 缓存版 29.97 背景 FPS |
| 8 | 三缓冲、分段 DMA、局部插值，扫描期间让出读盘带宽 | 保护前景，背景目标逐步提至 45 FPS |
| 9 | CPU0 模拟骑行，分项计时，复用干净图块和字形，跳过透明区域 | Scene14 → 19 城市 39.07 → 42.72，高速 36.41 → 39.80 FPS |
| 10 | 复用星月下方底色，增加天空开关，关闭时只恢复精灵区域 | Scene21 开启时城市 43.23、高速 38.69，关闭时两者约 60 背景 FPS |

[Scene21 实测与复现](doc/performance/starry-night/scene21.md) · [早期对照数据](doc/performance/starry-night/benchmarks.md) · [原生主题工程](themes/README.md) · [Agent 接入](code/tools/theme_compiler/AGENT.md) · [主题工坊与编译器](code/tools/theme_compiler/README.md) · [WiFi 资源切换（试验版）](doc/theme-wifi/native.md) · [开发技能](doc/skills/README.md)

数据来自同一块开发板的不同版本。车况由 CPU0 模拟，背景交接包括插值。Scene21 是源码基准，已有下载包仍以各自版本说明为准。

## 快速上手

**第一次使用**　[选主题](#主题图库) · [核对主板和固件包](#固件与烧录) · [看滚轮与触摸图解](doc/showcase/guide.md)

**第一次开发**　[查看代码目录](code/README.md) · [运行主机检查](#开发资料) · [复现星月夜 Scene21](doc/performance/starry-night/scene21.md)

以下操作适用于 **32 富春山居图、40 凯风快晴和 01 星月夜的五页版**。首次制作请先核对[硬件与烧录要求](doc/releases/flashing.md)。

1. 转动滚轮或左右滑动，依次切换 **主仪表 ↔ 电芯详情 ↔ 车辆状态 ↔ 驻车状态 ↔ 设置菜单**。长按 0.7 秒后松开回首页。
2. 首页短按直达设置选择。进入显示设置可改电压或电量、亮度和主题动效车速。转动调节，短按保存，长按放弃并回首页。
3. 使用带设备连接功能的固件时，首页点左下图标连接控制器，右下连接保护板。也可从设备管理进入。搜索结果每页最多 4 台，下拉下一页，上滑上一页，滚轮也可跨页选择。
4. 驻车状态下短按进入校准。保持车辆静止，选中「确认归零」再短按。默认选中取消。

[滚轮操作与版本区别](doc/showcase/guide.md) · [富春六页旧版](doc/bk7258-fuchun-20261214/RELEASE.md) · [凯风八页旧版](doc/bk7258-kaifeng-20261214/RELEASE.md)

## 仪表页面

富春山居图与凯风快晴沿用作者手调的首页构图。下方三套五页版的首页与驻车动图均来自 LVGL 主机模拟，使用模拟数据。三套动效车速均可在显示设置中调节，范围为 30–140 km/h，每格 5 km/h。下方三套预发布 ZIP 尚待实板验证。星月夜 Scene21 测速版另有实板记录，车况由 CPU0 模拟。

**版本区别**　公开源码默认使用离线接口，无法连接设备。以下五页版预发布 ZIP 已编入设备连接模块。演示读数不能用于行车。

### 富春山居图

**32 · 五页江风竹影版**　竹叶从下往上逐片点亮，远山薄雾和江面水纹随车速变化。芦苇迎风摆动，渔舟和屋舍保持静止。

[下载富春山居图固件](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip) · [烧录步骤](doc/releases/flashing.md#富春与凯风五页版) · [页面层级图](doc/landscape-five/32/navigation.png) · [启动动画](doc/landscape-five/32/startup.png) · [首页静帧](doc/landscape-five/32/frames/1.png)

[纯背景动图](doc/landscape-five/32/32-bg.png) · [四行设备列表](doc/landscape-five/32/lists.png) · [异常和确认状态](doc/landscape-five/32/more.png)

| 01<br>主仪表 | 02<br>电芯详情 | 03<br>车辆状态 |
| :---: | :---: | :---: |
| ![富春山居图主仪表，薄雾、芦苇与舟下涟漪随车速变化](doc/landscape-five/32/32.png) | ![32 串电压及最高最低值](doc/landscape-five/32/frames/2.png) | ![电机、控制器与主板温度](doc/landscape-five/32/frames/3.png) |
| 灯光与挡位<br>短按进设置 | 32 串同屏<br>压差与极值 | 温度与故障<br>[短按看详情](doc/landscape-five/32/frames/31.png) |
| **04<br>驻车状态** | **05<br>设置菜单** | **设置菜单<br>显示设置** |
| ![富春山居图驻车状态，山脊和地平线随横倾俯仰变化](doc/landscape-five/32/attitude.png) | ![设置菜单的三个入口](doc/landscape-five/32/frames/5.png) | ![首页读数、亮度和江风满幅车速](doc/landscape-five/32/frames/51.png) |
| [短按校准](doc/landscape-five/32/frames/41.png)<br>静置后确认 | [短按选择](doc/landscape-five/32/frames/50.png)<br>转动定位 | [电压或电量](doc/landscape-five/32/frames/511.png)<br>[屏幕亮度](doc/landscape-five/32/frames/512.png) |

| 江风满幅 | [设备管理](doc/landscape-five/32/lists.png) | 系统信息 |
| :---: | :---: | :---: |
| ![江风满幅车速默认 75 km/h](doc/landscape-five/32/frames/513.png) | ![保护板和控制器连接状态](doc/landscape-five/32/frames/52.png) | ![主控、屏幕、姿态传感器和主题存储信息](doc/landscape-five/32/frames/53.png) |
| 30–140<br>km/h | [保护板](doc/landscape-five/32/frames/521.png)<br>[控制器](doc/landscape-five/32/frames/522.png) | 硬件信息<br>短按返回 |

### 凯风快晴

**40 · 五页赤富士版**　云带掠过山脊，山脚光影流动。默认达到 75 km/h 后山口蓄热喷发，降至 71 km/h 或以下时逐渐回落。

[下载凯风快晴固件](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip) · [烧录步骤](doc/releases/flashing.md#富春与凯风五页版) · [页面层级图](doc/landscape-five/40/navigation.png) · [启动动画](doc/landscape-five/40/startup.png) · [首页静帧](doc/landscape-five/40/frames/1.png)

[纯背景动图](doc/landscape-five/40/40-bg.png) · [四行设备列表](doc/landscape-five/40/lists.png) · [异常和确认状态](doc/landscape-five/40/more.png)

| 01<br>主仪表 | 02<br>电芯详情 | 03<br>车辆状态 |
| :---: | :---: | :---: |
| ![凯风快晴主仪表，云带、山火与熔岩随车速变化](doc/landscape-five/40/40.png) | ![32 串电压及最高最低值](doc/landscape-five/40/frames/2.png) | ![电机、控制器与主板温度](doc/landscape-five/40/frames/3.png) |
| 灯光与挡位<br>短按进设置 | 32 串同屏<br>压差与极值 | 温度与故障<br>[短按看详情](doc/landscape-five/40/frames/31.png) |
| **04<br>驻车状态** | **05<br>设置菜单** | **设置菜单<br>显示设置** |
| ![凯风快晴驻车状态，山脊和地平线随横倾俯仰变化](doc/landscape-five/40/attitude.png) | ![设置菜单的三个入口](doc/landscape-five/40/frames/5.png) | ![首页读数、亮度和喷发速度](doc/landscape-five/40/frames/51.png) |
| [短按校准](doc/landscape-five/40/frames/41.png)<br>静置后确认 | [短按选择](doc/landscape-five/40/frames/50.png)<br>转动定位 | [电压或电量](doc/landscape-five/40/frames/511.png)<br>[屏幕亮度](doc/landscape-five/40/frames/512.png) |

| 喷发速度 | [设备管理](doc/landscape-five/40/lists.png) | 系统信息 |
| :---: | :---: | :---: |
| ![喷发速度默认 75 km/h](doc/landscape-five/40/frames/513.png) | ![保护板和控制器连接状态](doc/landscape-five/40/frames/52.png) | ![主控、屏幕、姿态传感器和主题存储信息](doc/landscape-five/40/frames/53.png) |
| 30–140<br>km/h | [保护板](doc/landscape-five/40/frames/521.png)<br>[控制器](doc/landscape-five/40/frames/522.png) | 硬件信息<br>短按返回 |

### 星月夜

**主干源码 · Scene21 双核版**　天空沿原画纹理流动，月亮缩小，电压和电流采用金蓝双色，取消底部弧线。月亮和星光随车速缩放，天空笔触可在显示设置中开关。[Scene21 实测](doc/performance/starry-night/scene21.md) · [主题代码](code/projects/wb5e_lvgl/ap/themes/001-starry-night/) · [构建与验证](code/README.md)。

**01 · 五页预览**（LVGL 主机模拟）　主仪表和显示设置来自 Scene21，其余页面沿用五页预发布版示例。滚轮在五个一级页面间循环，短按进入，长按 0.7 秒后松开回首页。

[下载旧版星月夜固件](https://github.com/ndsl95/BK7258/releases/download/starry-five-flow-pcb1-2-20261218/BK7258-PCB1_2-001-StarryNight-5-Flow.zip) · [烧录步骤](doc/releases/flashing.md#星月夜五页版) · [页面层级图](doc/starry-five/overview.png) · [启动动画和状态对照](doc/starry-five/firmware/README.md) · [首页静帧](doc/starry-five/firmware/scene21-home.png)

**旧版演示**　[纯背景动图](doc/starry-five/sky.png) · [村庄局部放大](doc/starry-five/village.png) · [五页操作动图](doc/starry-five/walkthrough.png) · [四行设备列表](doc/starry-five/firmware/lists.png)

| 01<br>主仪表 | 02<br>电芯详情 | 03<br>车辆状态 |
| :---: | :---: | :---: |
| ![星月夜 Scene21 主仪表，模拟车速从 75 降至 35 再回升](doc/starry-five/firmware/scene21.webp) | ![32 串电压及最高最低值](doc/starry-five/firmware/frames/2.png) | ![电机、控制器与主板温度](doc/starry-five/firmware/frames/3.png) |
| 灯光与挡位<br>短按进设置 | 32 串同屏<br>压差与极值 | 温度与故障<br>[短按看详情](doc/starry-five/firmware/frames/31.png) |
| **04<br>驻车状态** | **05<br>设置菜单** | **设置菜单<br>显示设置** |
| ![星月夜驻车状态，山脊和地平线随横倾俯仰变化](doc/starry-five/firmware/attitude.png) | ![设置菜单的三个入口](doc/starry-five/firmware/frames/5.png) | ![首页读数、亮度、日轮满幅和天空笔触](doc/starry-five/firmware/scene21-settings.png) |
| [短按校准](doc/starry-five/firmware/frames/41.png)<br>静置后确认 | [短按选择](doc/starry-five/firmware/frames/50.png)<br>转动定位 | [电压或电量](doc/starry-five/firmware/frames/511.png)<br>[屏幕亮度](doc/starry-five/firmware/frames/512.png) |

| 显示设置 · 日轮满幅车速 | [设置菜单 · 设备管理](doc/starry-five/firmware/README.md#搜索与选择设备) | 设置菜单 · 系统信息 |
| :---: | :---: | :---: |
| ![日轮满幅车速默认 75 km/h](doc/starry-five/firmware/frames/513.png) | ![保护板和控制器连接状态](doc/starry-five/firmware/frames/52.png) | ![主控、屏幕、姿态传感器和主题存储信息](doc/starry-five/firmware/frames/53.png) |
| 30–140 km/h<br>每格 5 km/h | [保护板连接](doc/starry-five/firmware/frames/521.png)<br>[控制器连接](doc/starry-five/firmware/frames/522.png) | 硬件信息<br>短按返回 |

完整版按远驱转速、90/100-18 轮胎和 4.7∶1 减速比估算车速。其他配置需重新标定。蓝牙在线与重连仍待实车验证，驻车姿态仅供静止时参考。

## 主题图库

| 主题分类 | 点击分类查看仪表 |
| --- | --- |
| 首批 42 套 | [已上板 3](#已上板的三套主题) · [风格设计 17](#风格设计) · [名画设计 22](#名画设计) |
| 新增 36 套 | [经典动漫 18](#经典动漫) · [汽车品牌 6](#汽车品牌) · [摩托车品牌 12](#摩托车品牌) |
| 女性向 30 套 | [花卉与自然 6](#花卉与自然) · [轻奢珠宝 6](#轻奢珠宝) · [可爱治愈 6](#可爱治愈) · [国风雅韵 6](#国风雅韵) · [酷飒女性 6](#酷飒女性) |

**首批 42 套主题中，富春山居图和凯风快晴由项目作者手动调整，其余 40 套由 AI 自动生成。** 富春和星月夜旧六页版、凯风旧八页版已有实板记录。三套五页版已完成主机模拟。星月夜 Scene21 测速版已上板验证天空开关、重启记忆和模拟车况下的帧率。公开离线版已编译，尚未上板复测。新增的 [43～108 号主题](doc/showcase/round66/README.md) 已分别编译并完成 LVGL 主机模拟，尚未上板。每个固件对应一套主题，换主题需要配套的固件和资源。

[40 套随速动效](doc/bk7258-motion-gallery-20261214/README.md) · [下载离线交互页](doc/bk7258-motion-gallery-20261214/index.html?raw=true) · [36 套新动效连播](doc/bk7258-motion-gallery-20261214/gallery.mp4) · [七页自由布局图鉴](doc/bk7258-free-dials-20261214/README.md)

下载交互页后用浏览器打开，拖动车速即可观察浪头倾泻、马蹄扬尘和灯塔扫光。交互页保留早期浏览器模拟稿，星月夜当前固件画面见[五页流动星空版](#星月夜)。

### 已上板的三套主题

| [32 富春山居图](#富春山居图) | [40 凯风快晴](#凯风快晴) | [01 星月夜](doc/starry-five/firmware/README.md) |
| :---: | :---: | :---: |
| ![富春山居图五页版，LVGL 主机模拟动画](doc/landscape-five/32/32.png) | ![凯风快晴五页版，LVGL 主机模拟动画](doc/landscape-five/40/40.png) | ![星月夜 Scene21，LVGL 主机模拟动画](doc/starry-five/firmware/scene21.webp) |
| **作者手动调整**<br>[五页预览](#富春山居图) · [下载固件](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip)<br>旧版已上板，新版待验证 | **作者手动调整**<br>[五页预览](#凯风快晴) · [下载固件](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip)<br>旧版已上板，新版待验证 | **AI 自动生成**<br>[五页预览](#星月夜) · [旧版固件](https://github.com/ndsl95/BK7258/releases/download/starry-five-flow-pcb1-2-20261218/BK7258-PCB1_2-001-StarryNight-5-Flow.zip)<br>Scene21 测速版已上板 |

[富春调整前后](doc/showcase/README.md#富春山居图调整前后) · [凯风调整前后](doc/showcase/README.md#凯风快晴的山体动效) · [星月夜五页交互预览](doc/starry-five/index.html?raw=true)（下载后打开） · [跳到装配动画](#装配动画)

### AI 自动生成的 39 套设计预览

[圆屏开发 Skills](doc/skills/README.md) · [星月夜双核渲染与性能优化案例](doc/performance/starry-night/README.md)

**这 39 套预览由 AI 使用[圆屏仪表设计 Skill（`round-dashboard-ui`）](doc/skills/round-dashboard-ui/SKILL.md) 自动实现，再由项目作者通过 Vibe Coding 逐轮调整。**

Skill 指导 AI 根据原画留白安排读数，沿画面轮廓布置刻度，并让景物随车速变化。以《奔马图》为例，AI 先把车速放在左下角，给马身留出空间。作者再用截图圈注和自然语言提出修改，AI 据此改写动画代码，让马蹄落地扬尘、蹬地飞墨。

下方的动态 PNG（APNG）循环演示模拟加速和减速。点击图片可放大，也可以[下载交互页](doc/bk7258-motion-gallery-20261214/index.html?raw=true)手动调速。这 39 套暂未提供对应固件，编号沿用原图鉴，01、32 和 40 见上方。

#### 风格设计

| 02<br>神奈川冲浪里 | 03<br>蒸汽波 | 04<br>复古像素游戏 | 05<br>吴带当风 |
| :---: | :---: | :---: | :---: |
| ![神奈川冲浪里，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/02.png) | ![蒸汽波，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/03.png) | ![复古像素游戏，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/04.png) | ![吴带当风，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/05.png) |
| **06<br>包豪斯** | **07<br>博朗极简** | **08<br>风格派** | **09<br>装饰艺术** |
| ![包豪斯，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/06.png) | ![博朗极简，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/07.png) | ![风格派，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/08.png) | ![装饰艺术，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/09.png) |
| **10<br>卡带未来** | **11<br>赛博朋克** | **12<br>原子朋克** | **13<br>敦煌壁画** |
| ![卡带未来，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/10.png) | ![赛博朋克，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/11.png) | ![原子朋克，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/12.png) | ![敦煌壁画，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/13.png) |
| **14<br>千里江山** | **15<br>反色水墨** | **16<br>波普艺术** | **17<br>复古拉花** |
| ![千里江山，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/14.png) | ![反色水墨，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/15.png) | ![波普艺术，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/16.png) | ![复古拉花，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/17.png) |
| **18<br>纪念碑谷** |  |  |  |
| ![纪念碑谷，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/18.png) |  |  |  |

#### 名画设计

| 19<br>睡莲 | 20<br>向日葵 | 21<br>夜间露天咖啡座 | 22<br>吻 |
| :---: | :---: | :---: | :---: |
| ![睡莲，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/19.png) | ![向日葵，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/20.png) | ![夜间露天咖啡座，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/21.png) | ![吻，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/22.png) |
| **23<br>黄道十二宫** | **24<br>几个圆** | **25<br>蜗牛** | **26<br>记忆的永恒** |
| ![黄道十二宫，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/23.png) | ![几个圆，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/24.png) | ![蜗牛，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/25.png) | ![记忆的永恒，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/26.png) |
| **27<br>呐喊** | **28<br>维特鲁威人** | **29<br>瑞鹤图** | **30<br>清明上河图** |
| ![呐喊，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/27.png) | ![维特鲁威人，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/28.png) | ![瑞鹤图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/29.png) | ![清明上河图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/30.png) |
| **31<br>溪山行旅图** | **33<br>鹊华秋色图** | **34<br>荷石水禽图** | **35<br>奔马图** |
| ![溪山行旅图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/31.png) | ![鹊华秋色图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/33.png) | ![荷石水禽图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/34.png) | ![奔马图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/35.png) |
| **36<br>虾趣** | **37<br>泼墨泼彩山水** | **38<br>燕子花图屏风** | **39<br>红白梅图屏风** |
| ![虾趣，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/36.png) | ![泼墨泼彩山水，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/37.png) | ![燕子花图屏风，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/38.png) | ![红白梅图屏风，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/39.png) |
| **41<br>大桥安宅骤雨** | **42<br>风神雷神图** |  |  |
| ![大桥安宅骤雨，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/41.png) | ![风神雷神图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/42.png) |  |  |

> **六页设计总览**　[风格主题 18 套](doc/showcase/themes/01-18.webp) · [名画主题 24 套](doc/showcase/themes/19-42.webp)
>
> 两张长图共 252 个界面，保留早期设计。现行布局见[富春山居图](#富春山居图)和[凯风快晴](#凯风快晴)。

### 新增主题

AI 使用 [round-dashboard-ui](doc/skills/round-dashboard-ui/SKILL.md) 自动绘制，项目作者通过 Vibe Coding 逐轮调整。以下 66 张动态 PNG（APNG）每 4 秒循环演示一次加速和减速。观察车速、刻度、转向灯和电流，也可以留意樱花飘落、彗星划过和水面泛起的波纹。

**[按编号下载固件](doc/releases/round66.md) · [烧录步骤](doc/releases/flashing.md#43108-号独立主题) · [指针对照](doc/showcase/round66/README.md#车速指针) · [状态图标对照](doc/showcase/round66/README.md#状态图标)**

**53 套主题换上了专属车速指针。** 玫瑰金的时针沿表盘转向，猫咪日记的橘猫、草莓蛋糕的草莓沿刻度移动并保持正立。61 号宝马保留双色横标，12 套摩托车沿刻度带整段填色。

每套主题对应一份独立运行固件。动图由固件的 LVGL 绘制代码在主机上生成，尚未上板或实车验证。表格里的「下载固件」可直接获取对应主题的预发布 ZIP。

[查看八页图鉴和原图下载](doc/showcase/round66/README.md) · [下载离线预览页](doc/showcase/round66/index.html?raw=true)（约 71 MiB，保存后用浏览器打开）

[经典动漫 18](#经典动漫) · [汽车品牌 6](#汽车品牌) · [摩托车品牌 12](#摩托车品牌) · [女性向设计 30](#女性向设计)

#### 经典动漫

43～60 号 · [主页面](doc/showcase/round66/sheets/43-60-main.webp) · [扩展页](doc/showcase/round66/sheets/43-60-extra.webp) · [返回分类](#主题图库)

| 43<br>幽灵公主<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-043-pointers-20261217.zip) | 44<br>宝可梦<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-044-pointers-20261217.zip) | 45<br>星际牛仔<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-045-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![43 幽灵公主行车首页](doc/showcase/round66/home/43.png) | ![44 宝可梦行车首页](doc/showcase/round66/home/44.png) | ![45 星际牛仔行车首页](doc/showcase/round66/home/45.png) |
| **46<br>头文字 D<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-046-pointers-20261217.zip)** | **47<br>数码宝贝<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-047-pointers-20261217.zip)** | **48<br>海贼王<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-048-pointers-20261217.zip)** |
| ![46 头文字 D行车首页](doc/showcase/round66/home/46.png) | ![47 数码宝贝行车首页](doc/showcase/round66/home/47.png) | ![48 海贼王行车首页](doc/showcase/round66/home/48.png) |
| **49<br>千与千寻<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-049-pointers-20261217.zip)** | **50<br>火影忍者<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-050-pointers-20261217.zip)** | **51<br>钢之炼金术师<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-051-pointers-20261217.zip)** |
| ![49 千与千寻行车首页](doc/showcase/round66/home/49.png) | ![50 火影忍者行车首页](doc/showcase/round66/home/50.png) | ![51 钢之炼金术师行车首页](doc/showcase/round66/home/51.png) |
| **52<br>死神<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-052-pointers-20261217.zip)** | **53<br>死亡笔记<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-053-pointers-20261217.zip)** | **54<br>天元突破<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-054-pointers-20261217.zip)** |
| ![52 死神行车首页](doc/showcase/round66/home/52.png) | ![53 死亡笔记行车首页](doc/showcase/round66/home/53.png) | ![54 天元突破行车首页](doc/showcase/round66/home/54.png) |
| **55<br>进击的巨人<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-055-pointers-20261217.zip)** | **56<br>你的名字。<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-056-pointers-20261217.zip)** | **57<br>鬼灭之刃<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-057-pointers-20261217.zip)** |
| ![55 进击的巨人行车首页](doc/showcase/round66/home/55.png) | ![56 你的名字。行车首页](doc/showcase/round66/home/56.png) | ![57 鬼灭之刃行车首页](doc/showcase/round66/home/57.png) |
| **58<br>咒术回战<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-058-pointers-20261217.zip)** | **59<br>间谍过家家<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-059-pointers-20261217.zip)** | **60<br>葬送的芙莉莲<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-060-pointers-20261217.zip)** |
| ![58 咒术回战行车首页](doc/showcase/round66/home/58.png) | ![59 间谍过家家行车首页](doc/showcase/round66/home/59.png) | ![60 葬送的芙莉莲行车首页](doc/showcase/round66/home/60.png) |

#### 汽车品牌

汽车和摩托车仪表的指针、色条与数字都显示车速，保留控制器报告的 P、1、2、3 状态。

61～66 号 · [主页面](doc/showcase/round66/sheets/61-66-main.webp) · [扩展页](doc/showcase/round66/sheets/61-66-extra.webp) · [返回分类](#主题图库)

| 61<br>宝马<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-061-20261217.zip) | 62<br>奥迪<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-062-pointers-20261217.zip) | 63<br>梅赛德斯-奔驰<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-063-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![61 宝马行车首页](doc/showcase/round66/home/61.png) | ![62 奥迪行车首页](doc/showcase/round66/home/62.png) | ![63 梅赛德斯-奔驰行车首页](doc/showcase/round66/home/63.png) |
| **64<br>阿斯顿·马丁<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-064-pointers-20261217.zip)** | **65<br>柯尼塞格<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-065-pointers-20261217.zip)** | **66<br>兰博基尼<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-066-pointers-20261217.zip)** |
| ![64 阿斯顿·马丁行车首页](doc/showcase/round66/home/64.png) | ![65 柯尼塞格行车首页](doc/showcase/round66/home/65.png) | ![66 兰博基尼行车首页](doc/showcase/round66/home/66.png) |

#### 摩托车品牌

色块按车速填满刻度带。宝马摩托保留左侧爬升段，顶部刻度水平排列。阿普利亚以 80 km/h 为中点，左右两端等高。

67～78 号 · [主页面](doc/showcase/round66/sheets/67-78-main.webp) · [扩展页](doc/showcase/round66/sheets/67-78-extra.webp) · [返回分类](#主题图库)

| 67<br>本田<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-067-20261217.zip) | 68<br>雅马哈<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-068-20261217.zip) | 69<br>铃木<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-069-20261217.zip) |
| :---: | :---: | :---: |
| ![67 本田行车首页](doc/showcase/round66/home/67.png) | ![68 雅马哈行车首页](doc/showcase/round66/home/68.png) | ![69 铃木行车首页](doc/showcase/round66/home/69.png) |
| **70<br>川崎<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-070-20261217.zip)** | **71<br>春风<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-071-20261217.zip)** | **72<br>钱江<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-072-20261217.zip)** |
| ![70 川崎行车首页](doc/showcase/round66/home/70.png) | ![71 春风行车首页](doc/showcase/round66/home/71.png) | ![72 钱江行车首页](doc/showcase/round66/home/72.png) |
| **73<br>凯越<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-073-20261217.zip)** | **74<br>升仕<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-074-20261217.zip)** | **75<br>宝马摩托<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-075-20261217.zip)** |
| ![73 凯越行车首页](doc/showcase/round66/home/73.png) | ![74 升仕行车首页](doc/showcase/round66/home/74.png) | ![75 宝马摩托行车首页](doc/showcase/round66/home/75.png) |
| **76<br>杜卡迪<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-076-20261217.zip)** | **77<br>阿普利亚<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-077-20261217.zip)** | **78<br>KTM<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-078-20261217.zip)** |
| ![76 杜卡迪行车首页](doc/showcase/round66/home/76.png) | ![77 阿普利亚行车首页](doc/showcase/round66/home/77.png) | ![78 KTM行车首页](doc/showcase/round66/home/78.png) |

#### 女性向设计

[花卉与自然 6](#花卉与自然) · [轻奢珠宝 6](#轻奢珠宝) · [可爱治愈 6](#可爱治愈) · [国风雅韵 6](#国风雅韵) · [酷飒女性 6](#酷飒女性)

##### 花卉与自然

79～84 号 · [主页面](doc/showcase/round66/sheets/79-84-main.webp) · [扩展页](doc/showcase/round66/sheets/79-84-extra.webp) · [返回分类](#主题图库)

| 79<br>樱花物语<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-079-pointers-20261217.zip) | 80<br>蓝色妖姬<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-080-pointers-20261217.zip) | 81<br>蝴蝶花园<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-081-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![79 樱花物语行车首页](doc/showcase/round66/home/79.png) | ![80 蓝色妖姬行车首页](doc/showcase/round66/home/80.png) | ![81 蝴蝶花园行车首页](doc/showcase/round66/home/81.png) |
| **82<br>莫奈花园<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-082-pointers-20261217.zip)** | **83<br>向日葵<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-083-pointers-20261217.zip)** | **84<br>蒲公英<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-084-pointers-20261217.zip)** |
| ![82 莫奈花园行车首页](doc/showcase/round66/home/82.png) | ![83 向日葵行车首页](doc/showcase/round66/home/83.png) | ![84 蒲公英行车首页](doc/showcase/round66/home/84.png) |

##### 轻奢珠宝

85～90 号 · [主页面](doc/showcase/round66/sheets/85-90-main.webp) · [扩展页](doc/showcase/round66/sheets/85-90-extra.webp) · [返回分类](#主题图库)

| 85<br>玫瑰金<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-085-pointers-20261217.zip) | 86<br>钻石之心<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-086-pointers-20261217.zip) | 87<br>翡翠之恋<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-087-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![85 玫瑰金行车首页](doc/showcase/round66/home/85.png) | ![86 钻石之心行车首页](doc/showcase/round66/home/86.png) | ![87 翡翠之恋行车首页](doc/showcase/round66/home/87.png) |
| **88<br>珍珠贝母<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-088-pointers-20261217.zip)** | **89<br>黑金山茶花<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-089-pointers-20261217.zip)** | **90<br>蒂芙尼蓝<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-090-pointers-20261217.zip)** |
| ![88 珍珠贝母行车首页](doc/showcase/round66/home/88.png) | ![89 黑金山茶花行车首页](doc/showcase/round66/home/89.png) | ![90 蒂芙尼蓝行车首页](doc/showcase/round66/home/90.png) |

##### 可爱治愈

91～96 号 · [主页面](doc/showcase/round66/sheets/91-96-main.webp) · [扩展页](doc/showcase/round66/sheets/91-96-extra.webp) · [返回分类](#主题图库)

| 91<br>奶油小熊<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-091-pointers-20261217.zip) | 92<br>猫咪日记<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-092-pointers-20261217.zip) | 93<br>草莓蛋糕<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-093-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![91 奶油小熊行车首页](doc/showcase/round66/home/91.png) | ![92 猫咪日记行车首页](doc/showcase/round66/home/92.png) | ![93 草莓蛋糕行车首页](doc/showcase/round66/home/93.png) |
| **94<br>水蜜桃<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-094-pointers-20261217.zip)** | **95<br>兔子小姐<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-095-pointers-20261217.zip)** | **96<br>云朵乐园<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-096-pointers-20261217.zip)** |
| ![94 水蜜桃行车首页](doc/showcase/round66/home/94.png) | ![95 兔子小姐行车首页](doc/showcase/round66/home/95.png) | ![96 云朵乐园行车首页](doc/showcase/round66/home/96.png) |

##### 国风雅韵

97～102 号 · [主页面](doc/showcase/round66/sheets/97-102-main.webp) · [扩展页](doc/showcase/round66/sheets/97-102-extra.webp) · [返回分类](#主题图库)

| 97<br>敦煌飞天<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-097-pointers-20261217.zip) | 98<br>凤冠霞帔<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-098-pointers-20261217.zip) | 99<br>青花瓷<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-099-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![97 敦煌飞天行车首页](doc/showcase/round66/home/97.png) | ![98 凤冠霞帔行车首页](doc/showcase/round66/home/98.png) | ![99 青花瓷行车首页](doc/showcase/round66/home/99.png) |
| **100<br>月下桂花<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-100-pointers-20261217.zip)** | **101<br>江南油纸伞<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-101-pointers-20261217.zip)** | **102<br>金鱼戏莲<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-102-pointers-20261217.zip)** |
| ![100 月下桂花行车首页](doc/showcase/round66/home/100.png) | ![101 江南油纸伞行车首页](doc/showcase/round66/home/101.png) | ![102 金鱼戏莲行车首页](doc/showcase/round66/home/102.png) |

##### 酷飒女性

103～108 号 · [主页面](doc/showcase/round66/sheets/103-108-main.webp) · [扩展页](doc/showcase/round66/sheets/103-108-extra.webp) · [返回分类](#主题图库)

| 103<br>黑粉赛车<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-103-pointers-20261217.zip) | 104<br>紫罗兰赛博<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-104-pointers-20261217.zip) | 105<br>烈焰玫瑰<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-105-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![103 黑粉赛车行车首页](doc/showcase/round66/home/103.png) | ![104 紫罗兰赛博行车首页](doc/showcase/round66/home/104.png) | ![105 烈焰玫瑰行车首页](doc/showcase/round66/home/105.png) |
| **106<br>冰雪女王<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-106-pointers-20261217.zip)** | **107<br>星空独角兽<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-107-pointers-20261217.zip)** | **108<br>暗夜黑猫<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-108-pointers-20261217.zip)** |
| ![106 冰雪女王行车首页](doc/showcase/round66/home/106.png) | ![107 星空独角兽行车首页](doc/showcase/round66/home/107.png) | ![108 暗夜黑猫行车首页](doc/showcase/round66/home/108.png) |

## 装配动画

| 整机分解与合拢 | 五层装配爆炸图 |
| :---: | :---: |
| <img src="doc/showcase/animations/assembly.gif" width="480" alt="仪表分层装配循环动画"> | <img src="doc/showcase/images/exploded.webp" width="480" alt="前压圈、屏幕、中框、主板与后盖"> |

从上到下依次为**前压圈、圆屏、中框、PCB1_2 主板、后盖**。模型简化了电子元件和紧固件。实际装配请按选型指南核对硅胶圈、螺母及螺钉。

[高清 MP4](doc/showcase/animations/assembly.mp4) · [交互装配文件](doc/bk7258-enclosure-hardware-20261214/assembly_interactive.html)（下载后打开） · [外壳与配件指南](doc/bk7258-enclosure-hardware-20261214/BK7258_外壳模型参数与配件选型指南.md) · [STEP、STL 与 Blender 模型](外壳/BK7258_Motorcycle_Enclosure_RevC/)

| 正面与屏幕 | 后盖安装位 | 侧面开孔与滚轮槽 |
| :---: | :---: | :---: |
| <img src="doc/showcase/images/front.webp" width="360" alt="富春主题整机正面"> | <img src="doc/showcase/images/rear.webp" width="360" alt="后盖安装位"> | <img src="doc/showcase/images/ports.webp" width="360" alt="侧面开孔"> |

[RevE 硬件设计进度与嘉立创工程](doc/reve-jlc-20261219/README.md) · SPI NAND 扩展仍在接线，尚未定版。

## 固件与烧录

**星月夜 Scene21**　**[下载星月夜 Scene21 固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-pcb1-2-20261220/BK7258-PCB1_2-001-StarryNight-Scene21-40.zip)** · [烧录说明](doc/releases/flashing.md#星月夜-scene21-回读版) · [预发布记录](https://github.com/ndsl95/BK7258/releases/tag/starry-scene21-pcb1-2-20261220)

**旧版及其他主题**　下表中的星月夜为早期流动星空版，不含 Scene21 优化。

**自行构建**　先看[开发入口](code/README.md)。复现 [Scene21](doc/performance/starry-night/scene21.md) 需要 16 MiB PSRAM 和 16 MiB U2。主程序与三份动画资源分开安装，刷写前请核对分区和资源摘要。

适用主板为 [RevC_JLC · PCB1_2](doc/revc-jlc-20261128/README.md)，使用 LC-OPEN-BK7258-MOD、ST77916 圆屏（360 × 360，QSPI1）和 LVGL 9。旧六页富春与星月夜需要 U2 共用字库。三套五页版各有独立主题资源，必须使用对应 ZIP 的安装器。

| 主题 | 当前可用资料 | 固件包 |
| --- | --- | --- |
| 32 富春山居图 · 五页江风竹影版 | [页面和状态](doc/landscape-five/README.md) · [烧录与校验](doc/releases/flashing.md#富春与凯风五页版) | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip) · [预发布版](https://github.com/ndsl95/BK7258/releases/tag/landscape-five-pcb1-2-20261218) |
| 40 凯风快晴 · 五页赤富士版 | [页面和状态](doc/landscape-five/README.md) · [烧录与校验](doc/releases/flashing.md#富春与凯风五页版) | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip) · [预发布版](https://github.com/ndsl95/BK7258/releases/tag/landscape-five-pcb1-2-20261218) |
| 01 星月夜 · 五页流动星空版 | [页面和状态](doc/starry-five/firmware/README.md) · [烧录与校验](doc/releases/flashing.md#星月夜五页版) | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-five-flow-pcb1-2-20261218/BK7258-PCB1_2-001-StarryNight-5-Flow.zip) · [预发布版](https://github.com/ndsl95/BK7258/releases/tag/starry-five-flow-pcb1-2-20261218) |
| 43～108 号 | [八页图鉴与状态对照](doc/showcase/round66/README.md) | [66 个独立 ZIP](doc/releases/round66.md) · [53 套指针版](https://github.com/ndsl95/BK7258/releases/tag/round53-pointers-pcb1-2-20261217) · [原版 66 套](https://github.com/ndsl95/BK7258/releases/tag/round66-pcb1-2-20261217) |

上表对应的三套早期五页版和 43～108 号预发布版需要 **16 MiB PSRAM 和 8 MiB U2**。先备份主控和 U2，核对 SHA-256，再按[对应主题的烧录步骤](doc/releases/flashing.md#按主题烧录)依次写入同一个 ZIP 的资源安装器和运行固件。

[版本与校验清单](doc/releases/README.md) · [编译与烧录说明](doc/releases/flashing.md) · [版本记录](doc/releases/changelog.md)

## 项目进度

[星月夜实板更新](#星月夜实板更新) 包含 160 MHz PSRAM、圆屏分段复制和月亮并行绘制。全星空开发版已拆分独立绘制模块。重构前后 60 帧 RGB565 模拟结果相同。以下版本记录按原发布包保留。

| 状态 | 内容 |
| --- | --- |
| 旧六页实板 | 未绑定开机演示、六页切换、驻车归零、显示偏好重启保留。部分滚轮操作通过串口注入验证 |
| 凯风快晴旧八页实板 | 外置版默认使用 [16 MiB PSRAM](doc/bk7258-psram16-20261215/README.md)，八页加载后显示池余量约 6.80 MiB。五次复位平均 2.03 秒发完首页首帧。串口模拟滚轮完成八页切换，核对 SC7A20 实时读数和姿态归零。喷发速度重启后保留。未绑定时车速为模拟值 |
| 完整版主机模拟已检查 | ANT 与远驱绑定、掉线重试、首页图标和页面跳转 |
| 富春与凯风 · 五页版 | 两套分别完成编译和 LVGL 主机模拟，公开附件已逐包下载校验，待实板验证 |
| 星月夜 · Scene21 双核源码 | 测速版实板验证通过，前景约 60 FPS。详见[实测数据与验证范围](doc/performance/starry-night/scene21.md) |
| 星月夜 · 五页流动星空预发布包 | 独立编译和 LVGL 主机模拟通过。已核对分层动效、四行设备列表及公开固件包，待实板验证 |
| 新增 66 套主题 | 已发布 [66 份独立预发布固件](doc/releases/round66.md)，其中 53 套已更新车速指针。完成 LVGL 主机模拟，待实板验证 |
| 待实测 | 双设备实车连接与回连、车速标定、新外壳装配与实拍、空白板完整安装 |

## 开发资料

从仓库根目录开始。使用 Bash、Python 3 和支持 C11 的编译器即可先做主机检查，无需连接主板或安装 Beken SDK。

1. 运行 `python3 code/scripts/theme_catalog.py list` 查看已接入外置 NOR 工程的 69 套主题、页数和资源路径。首页图库还包含设计预览。
2. 运行 `bash code/tests/check.sh` 检查原画动效、读数、指针、姿态页和模拟车况。
3. 改主题时先看[主题源码](code/projects/wb5e_lvgl/ap/themes/)和[资源编译器](code/tools/theme_compiler/README.md)。改刷新逻辑时先看[渲染引擎](code/projects/wb5e_lvgl/ap/theme_engine/)和[帧率记录](doc/performance/starry-night/scene21.md)。公开构建使用离线接口。

[构建与模拟命令](code/README.md) · [Agent 入口](AGENTS.md) · [五项开发技能](doc/skills/README.md) · [目录与提交速查表](doc/agents/README.md)

[主工程](code/projects/wb5e_lvgl/) · [页面与车速换算](code/projects/wb5e_lvgl/ap/ap_main.c) · [离线接口](code/projects/wb5e_lvgl/ap/bms_ble_offline.c) · [构建脚本](code/scripts/build.sh) · [外壳建模脚本](外壳/bk7258_enclosure.py) · [文档导航与早期测试](doc/README.md)

上游 SDK、工具链和本地网络配置不随仓库提供。01、32、40 五页版及 43～108 号的固件 ZIP 通过 GitHub Releases 分发。星月夜使用梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp) 画作素材，详见[美术资源说明](doc/bk7258-starry-night-20261212/README.md)。
