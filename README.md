# BK7258 电摩圆屏仪表

> [!IMPORTANT]
> **108 套主题中，目前只对 01 号「星月夜」做了专项优化，其余 107 套尚未优化。**
> 本页的 60 FPS 实测成绩仅适用于星月夜 Scene21 测速固件，不能代表其他主题。

**星月夜 Scene21 是本项目的操作定稿。** 在 1.8 英寸圆屏上，用一个滚轮或触摸完成翻页、查看车况和调整设置。后续主题将沿用这套操作逻辑，保留各自的画面和动效。

[Wi-Fi 更新](#wi-fi-更新) · [主题设置与自动回退](#主题设置与自动回退) · [五页操作](#仪表页面) · [开发手记](#星月夜开发手记) · [快速上手](#快速上手) · [固件与烧录](#固件与烧录) · [主题图库](#主题图库) · [装配动画](#装配动画) · [开发资料](#开发资料)

## 星月夜

<table>
<tr>
<td width="42%" align="center"><img src="doc/starry-five/firmware/scene21.webp" width="360" alt="星月夜 Scene21 主仪表，LVGL 模拟车速变化，月亮和星光随之缩放"><br><sub>Scene21 · LVGL 主机模拟</sub></td>
<td valign="middle">

**天空沿着原画的笔触流动。** 车速变化时，月亮和四颗星连续缩放。山脊、窗灯和墙面的光影各自流动，动画一直延伸到指针外圈。

**实板高速模拟，天空效果全开**

前景发屏 **60.00 FPS**<br>
背景交接 **59.97 FPS**（含插值）<br>
动画细节更新 **51.32 FPS**

[实板数据](#星月夜实板更新) · [开发手记](#星月夜开发手记) · [查看主题源码](code/projects/wb5e_lvgl/ap/themes/001-starry-night/)

</td>
</tr>
</table>

**[下载星月夜 v5 手机 OTA 包（BIN，10.93 MiB）](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-pcb1-2/StarryNight-Scene21-WiFi-OTA-v5-Public.bin)** · [首次安装用黑白固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-pcb1-2/BK7258-PCB1_2-Basic-v5-Public.zip) · [SHA-256](releases/StarryNight/20261220-ota-v5/SHA256SUMS)

> **首次安装请先看[烧录说明](doc/releases/flashing.md#星月夜-v5-public)。** 手机包只适用于配套的 v5 Public 接收固件。**黑白初装版和星月夜 OTA 版都只保留设备页面，不能搜索、绑定或连接蚂蚁保护板和远驱控制器。** 需要实车数据的开发者可自行实现数据接入。[手机更新步骤](#wi-fi-更新) · [实机故障回退结果](#实机测试结果)

## 仪表页面

**星月夜的五页操作**　转动滚轮或左右滑动，五页首尾循环。任意页按住滚轮或屏幕满 **0.7 秒**再松开，放弃未保存的调整并回到主仪表。

| 页面 | 短按滚轮 |
| --- | --- |
| 01 主仪表 | 直接进入设置选择 |
| 02 电芯详情 | 有数据时停留在总览，无数据时进入保护板连接页 |
| 03 车辆状态 | 查看故障详情，再按一次返回 |
| 04 驻车状态 | 打开姿态校准，默认选中取消。车辆静止后可选择确认归零 |
| 05 设置菜单 | 开始选择，转动定位，短按进入或确认 |

**星月夜专属设置**　在「设置菜单 → 显示设置」中，可以开关天空笔触，也可以把动画速度切换为 1×、1.5× 或 2×。默认开启天空笔触，速度为 1×，断电后保留设置。

<details>
<summary>星月夜  ·  01 · Scene21 与流动星空版　查看五页预览与设置说明</summary>

**主干源码 · Scene21 双核版**　天空沿原画纹理流动，月亮缩小，电压和电流采用金蓝双色，取消底部弧线。月亮和星光随车速缩放，天空笔触可在显示设置中开关。[Scene21 实测](doc/performance/starry-night/scene21.md) · [主题代码](code/projects/wb5e_lvgl/ap/themes/001-starry-night/) · [构建与验证](code/README.md)。

**01 · 五页预览**（LVGL 主机模拟）　主仪表和显示设置来自 Scene21，其余页面沿用五页预发布版示例。滚轮在五个一级页面间循环，短按进入，长按 0.7 秒后松开回首页。

[Scene21 烧录步骤](doc/releases/flashing.md#星月夜-scene21-回读版) · [旧版烧录步骤](doc/releases/flashing.md#星月夜五页版) · [页面层级图](doc/starry-five/overview.png) · [启动动画和状态对照](doc/starry-five/firmware/README.md) · [首页静帧](doc/starry-five/firmware/scene21-home.png)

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

</details>

<details>
<summary>滚轮、触摸、设备页面与驻车校准</summary>

1. 转动滚轮或左右滑动，依次切换 **主仪表 ↔ 电芯详情 ↔ 车辆状态 ↔ 驻车状态 ↔ 设置菜单**。长按 0.7 秒后松开回首页。
2. 首页短按直达设置选择。进入显示设置可改电压或电量、亮度和主题动效车速。转动调节，短按保存，长按放弃并回首页。
3. v5 Public 首页点左下图标可查看控制器页面，点右下图标可查看保护板页面。也可从「设备管理」进入。页面用于界面演示，不会发起设备连接。
4. 驻车状态下短按进入校准。保持车辆静止，选中「确认归零」再短按。默认选中取消。

[滚轮操作与版本区别](doc/showcase/guide.md) · [富春六页旧版](doc/bk7258-fuchun-20261214/RELEASE.md) · [凯风八页旧版](doc/bk7258-kaifeng-20261214/RELEASE.md)

三套五页版的动效车速均可在显示设置中调节，范围为 30–140 km/h，每格 5 km/h。

完整版按远驱转速、90/100-18 轮胎和 4.7∶1 减速比估算车速。其他配置需重新标定。蓝牙在线与重连仍待实车验证，驻车姿态仅供静止时参考。

</details>

## 星月夜实板更新

2026-12-19，PCB1_2 测速固件开启全部天空笔触，CPU0 以 50 Hz 模拟高速骑行。两分钟内发屏 7,210 次，背景重复 4 次。

| 前景发屏 | 背景交接（含插值） | 动画细节更新 |
| ---: | ---: | ---: |
| 60.00 FPS | 59.97 FPS | 51.32 FPS |

城市模拟下，前景发屏和背景交接均为 60.00 FPS。以上为实板模拟车况，未覆盖实车无线并发、功耗和长时间运行。

### 星月夜开发手记

**指针已经很顺了，为什么天空还会顿一下？** 仪表每秒可以发出 60 帧，其中有些帧只更新了指针和读数，天空仍沿用上一帧。即使换了一张背景，部分笔触也可能来自插值。因此，后面的实验分开记录发屏、背景交接和动画细节更新，另查最慢的一帧花了多久。

#### 从原画到第一版流动星空

**让笔触动起来。** 早期画面里多出了两团白云，和原画的卷云脱节。关掉可疑图层后，重新沿原画取样，让像素顺着笔触移动，越靠近边缘，移动幅度越小。每一帧都从原图出发，避免连续扭曲让画面逐渐走样。山脊、窗灯和墙面分别处理，暗处仍能看清村庄的轮廓。

**全效果只有 10.97 FPS。** 分项计时发现，绘制笔触约用 21.69 ms，位移和复制背景又各用约 15 ms。把部分复制交给 DMA 后，也只到 11.51 FPS。于是把可预测的绘制移到电脑端，先生成动画，再按 2×2 像素块保存变化区域。板上只解码需要的图块。同组对照中，实时绘制为 11.69 FPS，预渲染达到 21.95 FPS。

**动画快了，开机却要等。** 一次读完全部资源拖慢了首屏。改成先读首屏和各档起始帧，显示后再补齐。最初交替预读相邻档，车速来回变化时反而争抢带宽。后来优先读当前档，接近边界时再根据加减速方向准备下一档。

<details>
<summary>三个画面问题 · 月亮跳变、指针旁的静止天空、驻车页残影</summary>

| 看到的现象 | 排查和修正 |
| --- | --- |
| 低速加减速时，月亮突然变大或变小 | 月亮大小跟着四档底图切换，跨档做四帧淡变仍会跳。把月亮和四颗星从底图拆出，补齐背后的天空，按车速连续缩放。天空切档另设回差，减少临界点反复切换。 |
| 指针附近有一圈天空纹丝不动 | 早期为了保护刻度，排除了整圈像素。检查最高档 64 张底图，受检区域的 7,026 个像素全部没变。改为只保护真实刻度、弧线和文字等区域。实时变形让前景降至 51.81 FPS，缓存 16 个动画相位再插值，恢复到 59.95 FPS，代价是约 511 KiB 显示内存。 |
| 切到驻车姿态页，边缘还留着首页 | 绘制半径只有 175 像素，比可视圆少 5 像素。改为按 182 像素半径绘制再裁切，用程序检查 361 个横倾角和 3 个俯仰角组合下的圆屏覆盖。 |

[早期绘制、缓存与边缘问题记录](doc/performance/starry-night/optimization-history.md) · [早期测试数据](doc/performance/starry-night/benchmarks.md)

</details>

#### 12 月 19 日 · 让背景跟上指针

第一轮分核后，CPU1 负责仪表，CPU2 负责背景，前景达到 59.90 FPS，背景只有 29.95 FPS。到了 Scene21，天空笔触全开时，高速模拟下背景约 39 FPS。这轮的目标是保留全部笔触，让天空和指针尽量同步。

**先解决取帧时机。** 16 MiB PSRAM 从 120 MHz 提到 160 MHz，背景目标从 45 提到 60 FPS，实测却只到 51.55 FPS。检查复制顺序发现，提前复制时，新背景有时还没画完。改到绘制仪表前再取最新完成的背景，实测升到 58.70 FPS。接着沿圆屏轮廓分五段复制，减少四角的无效搬运，达到 59.50 FPS。

**再把月亮交给 CPU1。** 月亮在屏幕上方，DMA2D 复制下半屏时，CPU1 就能开始画月亮。两项工作同时进行，这轮高速测试的背景达到 60.00 FPS。继续把两颗小星移过去，CPU2 平均只省下 0.07 ms，CPU1 却多花了 0.24 ms，最后四颗星都留在 CPU2。

**最后处理偶发慢帧。** 60 FPS 下每帧约有 16.67 ms，平均值很容易掩盖偶尔一次超时。让 CPU2 先画外圈和地面，用 8 KiB 片内内存暂存星月下方的底色，再提前解码一部分已经就绪的素材。组合调整后，CPU2 单帧峰值从 **22.94 ms 降到 18.81 ms**。最终保留了这套方案，两分钟高速模拟中仍有 4 次背景重复。

<details>
<summary>逐步实测数据与未采用的方案</summary>

| 高速骑行模拟 | PSRAM | 背景目标 | 实测背景 FPS |
|---|---:|---:|---:|
| 原版提前复制 | 120 MHz | 45 | 38.68 |
| 提高内存频率 | 160 MHz | 45 | 45.01 |
| 提高背景帧率上限 | 160 MHz | 60 | 51.55 |
| 取帧时同步复制整幅背景 | 160 MHz | 60 | 58.70 |
| 按圆屏轮廓分五段复制 | 160 MHz | 60 | 59.50 |
| 月亮交给 CPU1，与 DMA 并行 | 160 MHz | 60 | 60.00 |
| **外圈优先，降低慢帧耗时** | 160 MHz | 60 | **59.97** |

以上是不同阶段的高速模拟记录，不能把每行差值都归因于单项改动。最后两行的取舍还考虑了慢帧耗时。

- **解除前景限帧**　短测中发屏达到 65.08 FPS，背景却降至 58.69 FPS。保留 60 FPS 上限，给背景留出时间。
- **给 CPU2 增加私有缓存**　单独测试没有改善，两组组合测试的背景降至 58.30 和 58.50 FPS。该选项只留在测速版。
- **提高显示 DMA 优先级**　第一轮参数没有作用到实际显示通道，结果作废。核实通道后重测，提高优先级仍无明显收益，保留默认配置。

[六项实验与取舍](doc/performance/starry-night/scene21.md#六项实验与取舍) · [三核复测日志](doc/performance/starry-night/data/scene21-bus-compare.txt)

</details>

#### 2× 动画下，天空为什么跟不上刷新速度

动画加速后，当前档最多有 32 帧需要轮换，原来的缓存只能放 24 帧。车速保持在同一档，也可能刚淘汰一帧就要重新从 U2 读取。改为 **40 个缓存槽**，装下当前档后还剩 8 个槽供跨档预读，同时优先回收其他档位中暂时用不到的帧。

| 高速 2× 同一测速固件 | 原策略 · 24 槽 | 新策略 · 40 槽 |
| --- | ---: | ---: |
| 前景发屏 | 59.96 FPS | 60.00 FPS |
| 背景交接 | 59.89 FPS | 60.00 FPS |
| 天空局部更新率（含插值） | 48.36 Hz | **56.81 Hz** |
| 缓存未命中 | 408 次 | **106 次** |

两组发屏都接近 60 FPS，差别主要在天空笔触的更新频率。每组各测 4 个约 10 秒的窗口。扩容和回收策略一起改变，新增内存占用 503,040 字节。

**仍待排查**　城市 2× 短测中，最长发屏间隔为 34.03 ms，原因尚未确定。1.5× 没有单独测速。不同主题的画面和资源量也不同，统一操作后仍要逐套测量。

[缓存对照与原始日志](doc/performance/starry-night/scene21.md#动画倍率与缓存扩容) · [优化总结与复测方法](doc/performance/starry-night/scene21.md#本轮优化总结) · [从源码构建](code/README.md)

### 星月夜十步优化

<details>
<summary>展开提频前的十步优化与实测数据</summary>

最初全效果约 11 FPS。下表记录提频前的十个优化阶段。早期测整幅画面，分核后分别测前景提交与背景交接。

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

[Scene21 实测与复现](doc/performance/starry-night/scene21.md) · [早期对照数据](doc/performance/starry-night/benchmarks.md)

</details>

## 快速上手

**108 套主题中，69 套有独立预发布固件，39 套仅供预览。** 这里的独立固件每包对应一套主题，换主题时要使用配套的程序和资源。

| 目标 | 从这里开始 |
| --- | --- |
| 选主题 | [五页版](#仪表页面) · [八页版](#新增主题) · [设计预览](#ai-自动生成的-39-套设计预览) |
| 制作仪表 | [核对 PCB1_2 主板](doc/revc-jlc-20261128/README.md) → [确认存储容量](#固件与烧录) → [按主题烧录](doc/releases/flashing.md) |
| 开发主题 | [原生参考工程](themes/README.md) → [构建与模拟](code/README.md) → [主机检查](#开发资料) |

> **公开源码默认离线运行。** v5 Public 仅提供设备界面和演示数据。Wi-Fi 用于本地更新。早期三套五页预发布包包含连接模块，使用前请核对版本。演示读数不能用于行车。

## 固件与烧录

### Wi-Fi 更新

**星月夜 v5 Public · PCB1_2 公开离线预发布版**　需要 8 MiB 主控 Flash、16 MiB PSRAM、16 MiB 外置 U2。只支持一套内置黑白主题和一套配套的星月夜。两套主题都不提供控制器或保护板连接功能，演示读数不能用于行车。

| 当前仪表 | 应下载的文件 | 安装方式 |
| --- | --- | --- |
| 首次安装、旧固件或旧分区 | [黑白初装 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-pcb1-2/BK7258-PCB1_2-Basic-v5-Public.zip) | 先备份两颗 Flash，核对[分区与串口烧录步骤](doc/releases/flashing.md#星月夜-v5-public)，再安装下方 OTA 包 |
| 已装配套的 v5 Public | [星月夜手机 OTA BIN](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-pcb1-2/StarryNight-Scene21-WiFi-OTA-v5-Public.bin) | 手机网页直接上传，无需解压 |

[预发布附件](https://github.com/ndsl95/BK7258/releases/tag/starry-scene21-ota-v5-pcb1-2) · [校验清单](releases/StarryNight/20261220-ota-v5/SHA256SUMS) · [构建与恢复](doc/whole-ota/README.md)

1. **先下载，再连热点。** 将 `StarryNight-Scene21-WiFi-OTA-v5-Public.bin` 保存到手机。停车并保持稳定供电，进入「设置菜单 → 主题设置 → 更新主题」，转动滚轮选「开启 WiFi」，短按确认。
2. 仪表重启到维护模式。手机连接屏幕显示的 `BK7258-xxxx`，密码 `12345678`。如提示无互联网，选择保持连接。上传前按住仪表滚轮可退出。
3. 在手机浏览器打开 [192.168.10.1](http://192.168.10.1/)，选择 BIN 并输入屏幕上的六位 PIN。上传到 100% 后仍要等待程序和动画写入，**请勿断电**。成功后仪表关闭热点，自动重启进入星月夜。

仅使用同一预发布版的配套 Public 文件。实测版、自编译版和公开版的配对材料不同。旧 Scene21 ZIP、串口镜像和[多主题试验版的 BKN2 文件](doc/theme-wifi/native.md)均不能上传。公开版共享测试配对材料，只适合台架试用。

### 主题设置与自动回退

首页短按滚轮，转到第 4 项「主题设置」。选择「选择主题」可查看当前主题。初装时第二项显示「未安装」，成功更新后显示「星月夜」。选中另一套主题并确认「立即重启」，仪表会记住选择。**手动切回黑白仍保留星月夜。**

每次启动星月夜，仪表都会检查基础图、天空笔触、表盘、3,397 个动画数据块和首帧显示。资源校验失败或加载超过 60 秒时，仪表会尝试保存黑白主题并自动重启。**故障回退会清除星月夜的可选标记**，需要重新上传。主程序损坏或升级时断电仍可能需要串口恢复。

### 实机测试结果

2026-12-20，在一台 PCB1_2 上用配对测试版完成以下验证。Public 版由同一版源码独立构建，四段资源与实测包一致，已通过主机测试，仍待单独上板。

| 测试 | 实机结果 |
| --- | --- |
| 主题切换与记忆（v4） | 黑白与星月夜双向切换成功。断电约 15 秒后恢复星月夜。黑白已验证重启记忆，未单独验证断电冷启动 |
| 手机整机更新（v5） | 从黑白首页进入维护模式，手机上传后自动进入星月夜。启动自检 **6.008 秒**，动画读取重试 0 次，首帧像素差异 0 |
| 动画损坏（v5） | 将天空笔触动画改动一位，设备检出错误 `failed=11`，自动重启到黑白首页，再次重启仍是黑白 |
| 测试后恢复（v5） | 恢复原始动画和主题记录，回读 1,921,024 字节与备份完全一致，星月夜自检 **6.002 秒** |

[查看串口记录与测试边界](doc/whole-ota/README.md#2026-12-20-单板验证) · [主题与自检源码](code/projects/wb5e_lvgl/ap/whole_ota/)

### 旧版 Scene21 分区回读包

**[下载星月夜 Scene21 · 40 槽缓存版 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-pcb1-2-20261220/BK7258-PCB1_2-001-StarryNight-Scene21-40.zip)** · [分区烧录说明](doc/releases/flashing.md#星月夜-scene21-回读版) · [预发布记录](https://github.com/ndsl95/BK7258/releases/tag/starry-scene21-pcb1-2-20261220)

**2026-12-20 · 实板回读预发布版**　适用于分区相同的 PCB1_2，需要 8 MiB 主控 Flash、16 MiB PSRAM 和 **16 MiB 外置 U2**。请先备份两颗 Flash，核对 [SHA-256](releases/StarryNight/20261220-scene21/SHA256SUMS)，再按包内 README.txt 分别写入。原板启动校验通过，尚未验证空白板完整恢复。其他 107 套主题尚未做专项优化。

### 早期星月夜与其他主题

预发布包适用于 [RevC_JLC · PCB1_2](doc/revc-jlc-20261128/README.md)，使用 LC-OPEN-BK7258-MOD 和 ST77916 圆屏（360 × 360，QSPI1）。**下表各包需要 16 MiB PSRAM 和 8 MiB U2，均待实板验证。**

| 主题 | 当前可用资料 | 固件包 |
| --- | --- | --- |
| 32 富春山居图 · 五页江风竹影版 | [页面和状态](doc/landscape-five/README.md) · [烧录与校验](doc/releases/flashing.md#富春与凯风五页版) | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip) · [预发布版](https://github.com/ndsl95/BK7258/releases/tag/landscape-five-pcb1-2-20261218) |
| 40 凯风快晴 · 五页赤富士版 | [页面和状态](doc/landscape-five/README.md) · [烧录与校验](doc/releases/flashing.md#富春与凯风五页版) | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip) · [预发布版](https://github.com/ndsl95/BK7258/releases/tag/landscape-five-pcb1-2-20261218) |
| 01 星月夜 · 旧版流动星空 | [页面和状态](doc/starry-five/firmware/README.md) · [烧录与校验](doc/releases/flashing.md#星月夜五页版) | [下载旧版 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-five-flow-pcb1-2-20261218/BK7258-PCB1_2-001-StarryNight-5-Flow.zip) · [预发布版](https://github.com/ndsl95/BK7258/releases/tag/starry-five-flow-pcb1-2-20261218) |
| 43～108 号 | [八页图鉴与状态对照](doc/showcase/round66/README.md) | [66 个独立 ZIP](doc/releases/round66.md) · [53 套指针版](https://github.com/ndsl95/BK7258/releases/tag/round53-pointers-pcb1-2-20261217) · [原版 66 套](https://github.com/ndsl95/BK7258/releases/tag/round66-pcb1-2-20261217) |

仅对上表中的旧版及其他主题，先备份主控和 U2，核对 SHA-256，再按[对应主题的烧录步骤](doc/releases/flashing.md#按主题烧录)依次写入同一个 ZIP 的资源安装器和运行固件。

> 星月夜旧版不含 Scene21 的天空笔触开关。使用 8 MiB U2 的设备请保留旧版，切勿写入 16 MiB 版资源。

[版本与校验清单](doc/releases/README.md) · [编译与烧录说明](doc/releases/flashing.md) · [版本记录](doc/releases/changelog.md)

## 主题图库

> **其余 107 套主题均未做专项优化**，包括已有五页版的富春山居图和凯风快晴。图库动图展示的是模拟效果，不能据此判断实板帧率。

**操作统一计划**　富春山居图和凯风快晴已有五页版，43～108 号仍用八页版，另有 39 套设计预览。后续将以星月夜为准，逐套统一翻页顺序、滚轮与触摸操作、设置确认和长按返回。

![三款圆屏仪表的 Blender 渲染，左起为星月夜、富春山居图、神奈川冲浪里](doc/showcase/images/cover.webp)

*从左到右为星月夜、富春山居图、神奈川冲浪里。整机为 Blender 渲染，读数为模拟数据。*

富春山居图和凯风快晴由作者手动调整，首批 42 套中的其余 40 套由 AI 生成。

| [32 富春山居图](#富春山居图) | [40 凯风快晴](#凯风快晴) |
| :---: | :---: |
| ![富春山居图五页版，LVGL 主机模拟动画](doc/landscape-five/32/32.png) | ![凯风快晴五页版，LVGL 主机模拟动画](doc/landscape-five/40/40.png) |

<a name="富春山居图"></a>

<details>
<summary>富春山居图  ·  32 · 江风竹影　查看五页预览与设置说明</summary>

**32 · 五页江风竹影版**　竹叶从下往上逐片点亮，远山薄雾和江面水纹随车速变化。芦苇迎风摆动，渔舟和屋舍保持静止。

[烧录步骤](doc/releases/flashing.md#富春与凯风五页版) · [页面层级图](doc/landscape-five/32/navigation.png) · [启动动画](doc/landscape-five/32/startup.png) · [首页静帧](doc/landscape-five/32/frames/1.png)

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

</details>

<a name="凯风快晴"></a>

<details>
<summary>凯风快晴  ·  40 · 赤富士　查看五页预览与设置说明</summary>

**40 · 五页赤富士版**　云带掠过山脊，山脚光影流动。默认达到 75 km/h 后山口蓄热喷发，降至 71 km/h 或以下时逐渐回落。

[烧录步骤](doc/releases/flashing.md#富春与凯风五页版) · [页面层级图](doc/landscape-five/40/navigation.png) · [启动动画](doc/landscape-five/40/startup.png) · [首页静帧](doc/landscape-five/40/frames/1.png)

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

</details>

| 主题 | 数量 | 可用内容 |
| --- | ---: | --- |
| [富春山居图、凯风快晴、星月夜](#仪表页面) | 3 | 五页动图与[预发布固件](#固件与烧录) |
| [风格设计](#风格设计) · [名画设计](#名画设计) | 39 | 随速动效，可[下载交互页](doc/bk7258-motion-gallery-20261214/index.html?raw=true)手动调速 |
| [经典动漫](#经典动漫) · [汽车品牌](#汽车品牌) · [摩托车品牌](#摩托车品牌) · [女性向设计](#女性向设计) | 66 | 八页图鉴与[逐套下载](doc/releases/round66.md) |

<a name="已上板的三套主题"></a>

[富春调整前后](doc/showcase/README.md#富春山居图调整前后) · [凯风调整前后](doc/showcase/README.md#凯风快晴的山体动效) · [星月夜五页交互预览](doc/starry-five/index.html?raw=true)（下载后打开）

### AI 自动生成的 39 套设计预览

<details>
<summary>创作过程与早期交互稿</summary>

[圆屏开发 Skills](doc/skills/README.md) · [星月夜双核渲染与性能优化案例](doc/performance/starry-night/README.md)

**这 39 套预览由 AI 使用[圆屏仪表设计 Skill（`round-dashboard-ui`）](doc/skills/round-dashboard-ui/SKILL.md) 自动实现，再由项目作者通过 Vibe Coding 逐轮调整。**

Skill 指导 AI 根据原画留白安排读数，沿画面轮廓布置刻度，并让景物随车速变化。以《奔马图》为例，AI 先把车速放在左下角，给马身留出空间。作者再用截图圈注和自然语言提出修改，AI 据此改写动画代码，让马蹄落地扬尘、蹬地飞墨。

[40 套随速动效](doc/bk7258-motion-gallery-20261214/README.md) · [下载离线交互页](doc/bk7258-motion-gallery-20261214/index.html?raw=true) · [36 套新动效连播](doc/bk7258-motion-gallery-20261214/gallery.mp4) · [七页自由布局图鉴](doc/bk7258-free-dials-20261214/README.md)

下载交互页后用浏览器打开，拖动车速即可观察浪头倾泻、马蹄扬尘和灯塔扫光。交互页保留早期浏览器模拟稿。

</details>

<a name="风格设计"></a>

<details>
<summary>风格设计 · 17 套</summary>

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

</details>

<a name="名画设计"></a>

<details>
<summary>名画设计 · 22 套</summary>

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

</details>

### 新增主题

**43～108 号 · 66 套八页主题**　动图来自 LVGL 主机模拟，每 4 秒循环一次。展开分类后可按编号下载独立预发布包。

[查看八页图鉴和原图下载](doc/showcase/round66/README.md) · [下载离线预览页](doc/showcase/round66/index.html?raw=true)（约 71 MiB，保存后用浏览器打开）

<details>
<summary>指针、状态图标与动效设计</summary>

AI 使用 [round-dashboard-ui](doc/skills/round-dashboard-ui/SKILL.md) 自动绘制，项目作者通过 Vibe Coding 逐轮调整。以下 66 张动态 PNG（APNG）每 4 秒循环演示一次加速和减速。观察车速、刻度、转向灯和电流，也可以留意樱花飘落、彗星划过和水面泛起的波纹。

**[按编号下载固件](doc/releases/round66.md) · [烧录步骤](doc/releases/flashing.md#43108-号独立主题) · [指针对照](doc/showcase/round66/README.md#车速指针) · [状态图标对照](doc/showcase/round66/README.md#状态图标)**

**53 套主题换上了专属车速指针。** 玫瑰金的时针沿表盘转向，猫咪日记的橘猫、草莓蛋糕的草莓沿刻度移动并保持正立。61 号宝马保留双色横标，12 套摩托车沿刻度带整段填色。

</details>

<a name="经典动漫"></a>

<details>
<summary>经典动漫 · 18 套</summary>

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

</details>

<a name="汽车品牌"></a>

<details>
<summary>汽车品牌 · 6 套</summary>

汽车和摩托车仪表的指针、色条与数字都显示车速，保留控制器报告的 P、1、2、3 状态。

61～66 号 · [主页面](doc/showcase/round66/sheets/61-66-main.webp) · [扩展页](doc/showcase/round66/sheets/61-66-extra.webp) · [返回分类](#主题图库)

| 61<br>宝马<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round66-pcb1-2-20261217/BK7258-PCB1_2-061-20261217.zip) | 62<br>奥迪<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-062-pointers-20261217.zip) | 63<br>梅赛德斯-奔驰<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-063-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![61 宝马行车首页](doc/showcase/round66/home/61.png) | ![62 奥迪行车首页](doc/showcase/round66/home/62.png) | ![63 梅赛德斯-奔驰行车首页](doc/showcase/round66/home/63.png) |
| **64<br>阿斯顿·马丁<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-064-pointers-20261217.zip)** | **65<br>柯尼塞格<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-065-pointers-20261217.zip)** | **66<br>兰博基尼<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-066-pointers-20261217.zip)** |
| ![64 阿斯顿·马丁行车首页](doc/showcase/round66/home/64.png) | ![65 柯尼塞格行车首页](doc/showcase/round66/home/65.png) | ![66 兰博基尼行车首页](doc/showcase/round66/home/66.png) |

</details>

<a name="摩托车品牌"></a>

<details>
<summary>摩托车品牌 · 12 套</summary>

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

</details>

#### 女性向设计

<a name="花卉与自然"></a>

<details>
<summary>花卉与自然 · 6 套</summary>

79～84 号 · [主页面](doc/showcase/round66/sheets/79-84-main.webp) · [扩展页](doc/showcase/round66/sheets/79-84-extra.webp) · [返回分类](#主题图库)

| 79<br>樱花物语<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-079-pointers-20261217.zip) | 80<br>蓝色妖姬<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-080-pointers-20261217.zip) | 81<br>蝴蝶花园<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-081-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![79 樱花物语行车首页](doc/showcase/round66/home/79.png) | ![80 蓝色妖姬行车首页](doc/showcase/round66/home/80.png) | ![81 蝴蝶花园行车首页](doc/showcase/round66/home/81.png) |
| **82<br>莫奈花园<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-082-pointers-20261217.zip)** | **83<br>向日葵<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-083-pointers-20261217.zip)** | **84<br>蒲公英<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-084-pointers-20261217.zip)** |
| ![82 莫奈花园行车首页](doc/showcase/round66/home/82.png) | ![83 向日葵行车首页](doc/showcase/round66/home/83.png) | ![84 蒲公英行车首页](doc/showcase/round66/home/84.png) |

</details>

<a name="轻奢珠宝"></a>

<details>
<summary>轻奢珠宝 · 6 套</summary>

85～90 号 · [主页面](doc/showcase/round66/sheets/85-90-main.webp) · [扩展页](doc/showcase/round66/sheets/85-90-extra.webp) · [返回分类](#主题图库)

| 85<br>玫瑰金<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-085-pointers-20261217.zip) | 86<br>钻石之心<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-086-pointers-20261217.zip) | 87<br>翡翠之恋<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-087-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![85 玫瑰金行车首页](doc/showcase/round66/home/85.png) | ![86 钻石之心行车首页](doc/showcase/round66/home/86.png) | ![87 翡翠之恋行车首页](doc/showcase/round66/home/87.png) |
| **88<br>珍珠贝母<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-088-pointers-20261217.zip)** | **89<br>黑金山茶花<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-089-pointers-20261217.zip)** | **90<br>蒂芙尼蓝<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-090-pointers-20261217.zip)** |
| ![88 珍珠贝母行车首页](doc/showcase/round66/home/88.png) | ![89 黑金山茶花行车首页](doc/showcase/round66/home/89.png) | ![90 蒂芙尼蓝行车首页](doc/showcase/round66/home/90.png) |

</details>

<a name="可爱治愈"></a>

<details>
<summary>可爱治愈 · 6 套</summary>

91～96 号 · [主页面](doc/showcase/round66/sheets/91-96-main.webp) · [扩展页](doc/showcase/round66/sheets/91-96-extra.webp) · [返回分类](#主题图库)

| 91<br>奶油小熊<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-091-pointers-20261217.zip) | 92<br>猫咪日记<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-092-pointers-20261217.zip) | 93<br>草莓蛋糕<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-093-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![91 奶油小熊行车首页](doc/showcase/round66/home/91.png) | ![92 猫咪日记行车首页](doc/showcase/round66/home/92.png) | ![93 草莓蛋糕行车首页](doc/showcase/round66/home/93.png) |
| **94<br>水蜜桃<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-094-pointers-20261217.zip)** | **95<br>兔子小姐<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-095-pointers-20261217.zip)** | **96<br>云朵乐园<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-096-pointers-20261217.zip)** |
| ![94 水蜜桃行车首页](doc/showcase/round66/home/94.png) | ![95 兔子小姐行车首页](doc/showcase/round66/home/95.png) | ![96 云朵乐园行车首页](doc/showcase/round66/home/96.png) |

</details>

<a name="国风雅韵"></a>

<details>
<summary>国风雅韵 · 6 套</summary>

97～102 号 · [主页面](doc/showcase/round66/sheets/97-102-main.webp) · [扩展页](doc/showcase/round66/sheets/97-102-extra.webp) · [返回分类](#主题图库)

| 97<br>敦煌飞天<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-097-pointers-20261217.zip) | 98<br>凤冠霞帔<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-098-pointers-20261217.zip) | 99<br>青花瓷<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-099-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![97 敦煌飞天行车首页](doc/showcase/round66/home/97.png) | ![98 凤冠霞帔行车首页](doc/showcase/round66/home/98.png) | ![99 青花瓷行车首页](doc/showcase/round66/home/99.png) |
| **100<br>月下桂花<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-100-pointers-20261217.zip)** | **101<br>江南油纸伞<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-101-pointers-20261217.zip)** | **102<br>金鱼戏莲<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-102-pointers-20261217.zip)** |
| ![100 月下桂花行车首页](doc/showcase/round66/home/100.png) | ![101 江南油纸伞行车首页](doc/showcase/round66/home/101.png) | ![102 金鱼戏莲行车首页](doc/showcase/round66/home/102.png) |

</details>

<a name="酷飒女性"></a>

<details>
<summary>酷飒女性 · 6 套</summary>

103～108 号 · [主页面](doc/showcase/round66/sheets/103-108-main.webp) · [扩展页](doc/showcase/round66/sheets/103-108-extra.webp) · [返回分类](#主题图库)

| 103<br>黑粉赛车<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-103-pointers-20261217.zip) | 104<br>紫罗兰赛博<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-104-pointers-20261217.zip) | 105<br>烈焰玫瑰<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-105-pointers-20261217.zip) |
| :---: | :---: | :---: |
| ![103 黑粉赛车行车首页](doc/showcase/round66/home/103.png) | ![104 紫罗兰赛博行车首页](doc/showcase/round66/home/104.png) | ![105 烈焰玫瑰行车首页](doc/showcase/round66/home/105.png) |
| **106<br>冰雪女王<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-106-pointers-20261217.zip)** | **107<br>星空独角兽<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-107-pointers-20261217.zip)** | **108<br>暗夜黑猫<br>[下载固件](https://github.com/ndsl95/BK7258/releases/download/round53-pointers-pcb1-2-20261217/BK7258-PCB1_2-108-pointers-20261217.zip)** |
| ![106 冰雪女王行车首页](doc/showcase/round66/home/106.png) | ![107 星空独角兽行车首页](doc/showcase/round66/home/107.png) | ![108 暗夜黑猫行车首页](doc/showcase/round66/home/108.png) |

</details>

## 装配动画

| 整机分解与合拢 | 五层装配爆炸图 |
| :---: | :---: |
| <img src="doc/showcase/animations/assembly.gif" width="480" alt="仪表分层装配循环动画"> | <img src="doc/showcase/images/exploded.webp" width="480" alt="前压圈、屏幕、中框、主板与后盖"> |

从上到下依次为**前压圈、圆屏、中框、PCB1_2 主板、后盖**。模型简化了电子元件和紧固件。实际装配请按选型指南核对硅胶圈、螺母及螺钉。

[高清 MP4](doc/showcase/animations/assembly.mp4) · [交互装配文件](doc/bk7258-enclosure-hardware-20261214/assembly_interactive.html)（下载后打开） · [外壳与配件指南](doc/bk7258-enclosure-hardware-20261214/BK7258_外壳模型参数与配件选型指南.md) · [STEP、STL 与 Blender 模型](外壳/BK7258_Motorcycle_Enclosure_RevC/)

<details>
<summary>查看正面、后盖与滚轮槽</summary>

| 正面与屏幕 | 后盖安装位 | 侧面开孔与滚轮槽 |
| :---: | :---: | :---: |
| <img src="doc/showcase/images/front.webp" width="360" alt="富春主题整机正面"> | <img src="doc/showcase/images/rear.webp" width="360" alt="后盖安装位"> | <img src="doc/showcase/images/ports.webp" width="360" alt="侧面开孔"> |

</details>

[RevE 硬件设计进度与嘉立创工程](doc/reve-jlc-20261219/README.md) · SPI NAND 扩展仍在接线，尚未定版。

## 项目进度

星月夜配对测试版已完成[手机 OTA、启动自检与动画故障回退实测](#实机测试结果)。

三套五页版和 66 套八页版均已完成主机模拟。富春、星月夜旧六页版和凯风旧八页版有实板记录。星月夜 Scene21 测速版已上板，公开离线构建仍待上板复测。

**待验证**　双设备实车连接与回连、车速标定、新外壳装配和空白板完整安装。

<details>
<summary>按版本查看实板与主机模拟记录</summary>

| 状态 | 内容 |
| --- | --- |
| 旧六页实板 | 未绑定开机演示、六页切换、驻车归零、显示偏好重启保留。部分滚轮操作通过串口注入验证 |
| 凯风快晴旧八页实板 | 外置版默认使用 [16 MiB PSRAM](doc/bk7258-psram16-20261215/README.md)，八页加载后显示池余量约 6.80 MiB。五次复位平均 2.03 秒发完首页首帧。串口模拟滚轮完成八页切换，核对 SC7A20 实时读数和姿态归零。喷发速度重启后保留。未绑定时车速为模拟值 |
| 完整版主机模拟已检查 | ANT 与远驱绑定、掉线重试、首页图标和页面跳转 |
| 富春与凯风 · 五页版 | 两套分别完成编译和 LVGL 主机模拟，公开附件已逐包下载校验，待实板验证 |
| 星月夜 · Scene21 回读版 | [已发布分区镜像](#固件与烧录)。原板程序两次回读一致，U2 主动画由源码重建，3,397 个分块校验值均与程序内置表一致。 |
| 星月夜 · Scene21 双核源码 | 测速版实板验证通过，前景约 60 FPS。详见[实测数据与验证范围](doc/performance/starry-night/scene21.md) |
| 星月夜 · 五页流动星空预发布包 | 独立编译和 LVGL 主机模拟通过。已核对分层动效、四行设备列表及公开固件包，待实板验证 |
| 新增 66 套主题 | 已发布 [66 份独立预发布固件](doc/releases/round66.md)，其中 53 套已更新车速指针。完成 LVGL 主机模拟，待实板验证 |

旧六页富春与星月夜需要 U2 共用字库。全星空开发版重构前后 60 帧 RGB565 模拟结果相同。

</details>

## 开发资料

调整其他主题时，先对照[星月夜五页操作](#仪表页面)和[共享导航代码](code/projects/wb5e_lvgl/ap/ui/five_page/)。主题动效、缓存预算和帧率按各自画面单独验证。

从仓库根目录开始。使用 Bash、Python 3 和支持 C11 的编译器即可先做主机检查，无需连接主板或安装 Beken SDK。

```bash
python3 code/scripts/theme_catalog.py list
bash code/tests/check.sh
```

第一条命令列出 69 套外置 NOR 主题的编号、页数和资源路径。第二条检查动效、读数、指针、姿态页和模拟车况。

- **制作主题**　[原生主题工程](themes/README.md) · [Agent 接入](code/tools/theme_compiler/AGENT.md) · [主题工坊与编译器](code/tools/theme_compiler/README.md) · [WiFi 资源切换（试验版）](doc/theme-wifi/native.md) · [开发技能](doc/skills/README.md)
- **修改固件**　[主题源码](code/projects/wb5e_lvgl/ap/themes/) · [渲染引擎](code/projects/wb5e_lvgl/ap/theme_engine/) · [构建与模拟命令](code/README.md)
- **查阅文档**　[文档导航](doc/README.md) · [Agent 入口](AGENTS.md) · [目录与提交速查表](doc/agents/README.md)

<details>
<summary>开源范围、协议说明与工程文件</summary>

**开源范围**　蚂蚁 ANT 保护板和远驱 FarDriver 控制器的蓝牙连接及协议实现来自作者对官方 APK 的逆向分析，未随仓库公开。自制锂电池常用的 ANT、JK 保护板可查阅对应型号的公开协议。SIF 一线通可参考作者的 SIF 项目，或用逻辑分析仪核对信号。作者使用远驱 72530 采样，蓝德及原厂控制器的兼容性需按实物验证。

[主工程](code/projects/wb5e_lvgl/) · [页面与车速换算](code/projects/wb5e_lvgl/ap/ap_main.c) · [离线接口](code/projects/wb5e_lvgl/ap/bms_ble_offline.c) · [构建脚本](code/scripts/build.sh) · [外壳建模脚本](外壳/bk7258_enclosure.py) · [文档导航与早期测试](doc/README.md)

上游 SDK、工具链和本地网络配置不随仓库提供。01、32、40 五页版及 43～108 号的固件 ZIP 通过 GitHub Releases 分发。星月夜使用梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp) 画作素材，详见[美术资源说明](doc/bk7258-starry-night-20261212/README.md)。

</details>
