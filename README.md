# BK7258 电摩圆屏仪表

一块 1.8 英寸圆屏，一个滚轮。公开源码保留仪表界面、主题、驻车姿态和显示设置。
**蚂蚁 ANT 保护板和远驱 FarDriver 控制器的蓝牙连接及协议实现因为是个人反编译官方APK实现,所以不方面公开.不过手搓锂电池常用ANT JK保护板其实在网上具有公开得协议.至于SIF一线通,可以参考本人的SIF项目,也可以用逻辑分析仪自己抓取.不过个人抓取得控制器是远驱72530(蓝徳应该也可以用),如果你的车是原厂控制器,协议可能会有具体区别,建议自己回去验证**

[上手](#快速上手) · [功能](#仪表页面) · [42 套主题](#主题图库) · [装配](#装配动画) · [固件](#固件与烧录) · [进度](#项目进度)

![三款圆屏仪表的 Blender 渲染，左起为星月夜、富春山居图、神奈川冲浪里](doc/showcase/images/cover.webp)

*中间的富春山居图由作者手动调整，左侧星月夜和右侧神奈川冲浪里由 AI 自动生成。整机为模型渲染，读数为模拟数据。*

## 快速上手

以下操作以 **PCB1_2 · 富春山居图竹叶版**为例。已烧录的仪表可直接操作，首次制作请先看[硬件与固件要求](doc/releases/flashing.md)。

> **公开版仅供演示。** 开机后首页自动演示，车速等模拟读数不能用作行车数据。第 3、4 页显示蓝牙服务不可用，不会读取已有绑定或自动连接设备。

1. **转动滚轮翻页。** 第 3 页和第 4 页保留设备界面，搜索按钮已禁用。
2. **查看驻车姿态。** 第 5 页短按进入，保持静止并长按归零，短按返回。
3. **切换电压或电量。** 第 6 页短按，转动切换，再短按保存。长按取消。未选中时长按回首页。

使用凯风快晴时，从首页反向翻一页进入[第 8 页驻车姿态](doc/showcase/guide.md#凯风快晴的驻车姿态)，再反向翻一页可[调节喷发速度](doc/showcase/guide.md#调节喷发速度)，默认 75 km/h。

[滚轮操作与版本区别](doc/showcase/guide.md) · [查看完整版连接图标](doc/bk7258-fuchun-20261214/link.png)

## 仪表页面

下面两套主题都由项目作者手动调整。行车首页 GIF 使用同一组模拟数据，每 10 秒循环一次，方便对比同一车速下的竹叶刻度和火山动效。富春山居图有六个主页面，凯风快晴增加了第 7 页「喷发速度」和第 8 页「驻车姿态」。

**版本区别**　图中为完整版的模拟界面，公开版第 3、4 页无法连接设备。

### 富春山居图

**32 · 竹叶版**　车速升高时，右侧竹叶从下往上逐片点亮，降速时依次熄灭。[首页静帧](doc/showcase/pages/01.png) · [驻车姿态](doc/showcase/pages/tilt.png)

| 01<br>行车仪表 | 02<br>电池保护板 | 03<br>保护板连接 |
| :---: | :---: | :---: |
| ![富春山居图行车首页，模拟车速与竹叶刻度同步变化](doc/showcase/animations/fuchun.gif) | ![电芯详情](doc/showcase/pages/02.png) | ![保护板连接](doc/showcase/pages/03.png) |
| 车速与挡位<br>电流与电压 | 单体电压<br>最大压差 | ANT 搜索<br>绑定与解绑 |
| **04<br>控制器连接** | **05<br>温度与故障** | **06<br>显示设置** |
| ![远驱控制器连接](doc/showcase/pages/04.png) | ![温度与故障](doc/showcase/pages/05.png) | ![显示设置](doc/showcase/pages/06.png) |
| 远驱转速<br>连接状态 | 短按进入<br>驻车姿态 | 切换电压<br>或剩余电量 |

### 凯风快晴

**40 · 火山版**　加速时山脊逐渐亮起。默认达到 75 km/h 后开始向喷发过渡，降至 71 km/h 或以下时逐渐回落。下方动图演示 80 km/h 设置。[首页静帧](doc/showcase/themes/kaifeng.png) · [单串详情](doc/bk7258-kaifeng-20261214/cell.png) · [驻车姿态](doc/bk7258-kaifeng-20261214/ui-07.png)

| 01<br>行车仪表 | 02<br>电池保护板 | 03<br>保护板连接 |
| :---: | :---: | :---: |
| ![凯风快晴行车首页，模拟加速时山体升温并喷发，减速后回落](doc/showcase/animations/kaifeng.gif) | ![凯风快晴电芯电压](doc/bk7258-kaifeng-20261214/ui-02.png) | ![凯风快晴保护板连接](doc/bk7258-kaifeng-20261214/ui-03.png) |
| 车速与挡位<br>火山动效 | 32 串电芯<br>短按看详情 | [搜索保护板](doc/showcase/guide.md#凯风快晴的连接页)<br>绑定与解绑 |
| **04<br>控制器连接** | **05<br>温度与故障** | **06<br>显示设置** |
| ![凯风快晴远驱控制器](doc/bk7258-kaifeng-20261214/ui-04.png) | ![凯风快晴温度与故障](doc/bk7258-kaifeng-20261214/ui-05.png) | ![凯风快晴显示设置](doc/bk7258-kaifeng-20261214/ui-06.png) |
| [搜索控制器](doc/showcase/guide.md#凯风快晴的连接页)<br>远驱转速与连接状态 | 短按回首页 | 切换电压<br>或剩余电量 |

| 07 · 喷发速度 | 调节中 | 08 · 驻车姿态 |
| :---: | :---: | :---: |
| ![默认喷发速度 75 km/h](doc/bk7258-kaifeng-20261214/vent-speed.png) | ![调到 80 km/h，等待确认](doc/bk7258-kaifeng-20261214/vent-adjust.png) | ![固定车身标记、随角度变化的山景和三轴加速度](doc/bk7258-kaifeng-20261214/ui-07.png) |
| [短按开始调节](doc/showcase/guide.md#调节喷发速度)<br>30–140 km/h，每格 5 km/h | 短按保存<br>长按取消 | [静置后长按归零](doc/showcase/guide.md#凯风快晴的驻车姿态)<br>短按回首页 |

完整版按远驱转速、90/100-18 轮胎和 4.7∶1 减速比估算车速。其他配置需重新标定。蓝牙在线与重连仍待实车验证，驻车姿态仅供静止时参考。

## 主题图库

**42 套主题中，富春山居图和凯风快晴由项目作者手动调整，其余 40 套由 AI 自动生成。** 其中富春山居图、凯风快晴和星月夜已有实板记录。每个固件对应一套主题，换主题需要配套的固件和资源。

[40 套随速动效](doc/bk7258-motion-gallery-20261214/README.md) · [下载离线交互页](doc/bk7258-motion-gallery-20261214/index.html?raw=true) · [36 套新动效连播](doc/bk7258-motion-gallery-20261214/gallery.mp4) · [七页自由布局图鉴](doc/bk7258-free-dials-20261214/README.md)

下载交互页后用浏览器打开，拖动车速即可观察浪头倾泻、马蹄扬尘和灯塔扫光。动效使用模拟数据，星月夜的新版动效也仅在浏览器中验证。

### 已上板的三套主题

| [32 富春山居图](doc/bk7258-fuchun-20261214/RELEASE.md) | [40 凯风快晴](doc/bk7258-kaifeng-20261214/RELEASE.md) | [01 星月夜](doc/bk7258-starry-night-20261212/README.md) |
| :---: | :---: | :---: |
| ![富春山居图，项目作者手动调整，已上板，首页模拟动画](doc/showcase/animations/fuchun.gif) | ![凯风快晴，项目作者手动调整，已上板，首页模拟动画](doc/showcase/animations/kaifeng.gif) | ![星月夜，AI 自动生成，已上板](doc/showcase/themes/starry.png) |
| **作者手动调整**<br>[六页预览](#富春山居图) | **作者手动调整**<br>[八页预览](#凯风快晴) | **AI 自动生成** |

[富春调整前后](doc/showcase/README.md#富春山居图调整前后) · [凯风调整前后](doc/showcase/README.md#凯风快晴的山体动效) · [星月夜交互预览文件](doc/bk7258-starry-night-20261212/preview.html)（下载后打开） · [跳到装配动画](#装配动画)

### AI 自动生成的 39 套设计预览

**这 39 套预览由 AI 使用[圆屏仪表设计 Skill（`round-dashboard-ui`）](doc/skills/round-dashboard-ui/SKILL.md) 自动实现，再由项目作者通过 Vibe Coding 逐轮调整。**

Skill 指导 AI 根据原画留白安排读数，沿画面轮廓布置刻度，并让景物随车速变化。以《奔马图》为例，AI 先把车速放在左下角，给马身留出空间。作者再用截图圈注和自然语言提出修改，AI 据此改写动画代码，让马蹄落地扬尘、蹬地飞墨。

下方的动态 PNG（APNG）循环演示模拟加速和减速。点击图片可放大，也可以[下载交互页](doc/bk7258-motion-gallery-20261214/index.html?raw=true)手动调速。这 39 套暂未提供对应固件，编号沿用原图鉴，01、32 和 40 见上方。

| 02<br>神奈川冲浪里 | 03<br>蒸汽波 | 04<br>复古像素游戏 | 05<br>吴带当风 |
| :---: | :---: | :---: | :---: |
| ![神奈川冲浪里，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/02.png) | ![蒸汽波，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/03.png) | ![复古像素游戏，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/04.png) | ![吴带当风，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/05.png) |
| **06<br>包豪斯** | **07<br>博朗极简** | **08<br>风格派** | **09<br>装饰艺术** |
| ![包豪斯，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/06.png) | ![博朗极简，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/07.png) | ![风格派，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/08.png) | ![装饰艺术，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/09.png) |

| 10<br>卡带未来 | 11<br>赛博朋克 | 12<br>原子朋克 | 13<br>敦煌壁画 |
| :---: | :---: | :---: | :---: |
| ![卡带未来，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/10.png) | ![赛博朋克，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/11.png) | ![原子朋克，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/12.png) | ![敦煌壁画，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/13.png) |
| **14<br>千里江山** | **15<br>反色水墨** | **16<br>波普艺术** | **17<br>复古拉花** |
| ![千里江山，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/14.png) | ![反色水墨，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/15.png) | ![波普艺术，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/16.png) | ![复古拉花，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/17.png) |

| 18<br>纪念碑谷 | 19<br>睡莲 | 20<br>向日葵 | 21<br>夜间露天咖啡座 |
| :---: | :---: | :---: | :---: |
| ![纪念碑谷，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/18.png) | ![睡莲，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/19.png) | ![向日葵，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/20.png) | ![夜间露天咖啡座，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/21.png) |
| **22<br>吻** | **23<br>黄道十二宫** | **24<br>几个圆** | **25<br>蜗牛** |
| ![吻，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/22.png) | ![黄道十二宫，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/23.png) | ![几个圆，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/24.png) | ![蜗牛，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/25.png) |

| 26<br>记忆的永恒 | 27<br>呐喊 | 28<br>维特鲁威人 | 29<br>瑞鹤图 |
| :---: | :---: | :---: | :---: |
| ![记忆的永恒，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/26.png) | ![呐喊，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/27.png) | ![维特鲁威人，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/28.png) | ![瑞鹤图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/29.png) |
| **30<br>清明上河图** | **31<br>溪山行旅图** | **33<br>鹊华秋色图** | **34<br>荷石水禽图** |
| ![清明上河图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/30.png) | ![溪山行旅图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/31.png) | ![鹊华秋色图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/33.png) | ![荷石水禽图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/34.png) |

| 35<br>奔马图 | 36<br>虾趣 | 37<br>泼墨泼彩山水 | 38<br>燕子花图屏风 |
| :---: | :---: | :---: | :---: |
| ![奔马图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/35.png) | ![虾趣，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/36.png) | ![泼墨泼彩山水，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/37.png) | ![燕子花图屏风，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/38.png) |
| **39<br>红白梅图屏风** | **41<br>大桥安宅骤雨** | **42<br>风神雷神图** |   |
| ![红白梅图屏风，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/39.png) | ![大桥安宅骤雨，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/41.png) | ![风神雷神图，AI 自动生成，随速动效预览](doc/showcase/themes/gallery/42.png) |   |

> **六页设计总览**　[风格主题 18 套](doc/showcase/themes/01-18.webp) · [名画主题 24 套](doc/showcase/themes/19-42.webp)
>
> 两张长图共 252 个界面，保留早期设计。现行布局见[富春山居图](#富春山居图)和[凯风快晴](#凯风快晴)。

## 装配动画

| 整机分解与合拢 | 五层装配爆炸图 |
| :---: | :---: |
| <img src="doc/showcase/animations/assembly.gif" width="480" alt="仪表分层装配循环动画"> | <img src="doc/showcase/images/exploded.webp" width="480" alt="前压圈、屏幕、中框、主板与后盖"> |

从上到下依次为**前压圈、圆屏、中框、PCB1_2 主板、后盖**。模型简化了电子元件和紧固件。实际装配请按选型指南核对硅胶圈、螺母及螺钉。

[高清 MP4](doc/showcase/animations/assembly.mp4) · [交互装配文件](doc/bk7258-enclosure-hardware-20261214/assembly_interactive.html)（下载后打开） · [外壳与配件指南](doc/bk7258-enclosure-hardware-20261214/BK7258_外壳模型参数与配件选型指南.md) · [STEP、STL 与 Blender 模型](外壳/BK7258_Motorcycle_Enclosure_RevC/)

| 正面与屏幕 | 后盖安装位 | 侧面开孔与滚轮槽 |
| :---: | :---: | :---: |
| <img src="doc/showcase/images/front.webp" width="360" alt="富春主题整机正面"> | <img src="doc/showcase/images/rear.webp" width="360" alt="后盖安装位"> | <img src="doc/showcase/images/ports.webp" width="360" alt="侧面开孔"> |

## 固件与烧录

适用主板为 [RevC_JLC · PCB1_2](doc/revc-jlc-20261128/README.md)，使用 LC-OPEN-BK7258-MOD、ST77916 圆屏（360 × 360，QSPI1）和 LVGL 9。富春山居图和星月夜需要 U2 共用字库。新版凯风快晴使用独立字形，外置版需先安装配套资源。

| 主题 | 当前可用资料 | 固件包 |
| --- | --- | --- |
| 富春山居图 · 竹叶版 | [源码构建与实板记录](doc/bk7258-fuchun-20261214/RELEASE.md) | 已离线归档，尚未发布 |
| 凯风快晴 · 火山版 | [八页预览](doc/bk7258-kaifeng-20261214/RELEASE.md) · [启动动画与外置资源实测](doc/bk7258-kaifeng-nor-20261215/README.md) | 已上板，尚未发布 |
| 星月夜 | [主题资源](doc/bk7258-starry-night-20261212/README.md) · [分步安装](doc/bk7258-starry-deploy-20261212/README.md) | 历史包已归档，尚未发布 |

[版本与校验清单](doc/releases/README.md) · [编译与烧录说明](doc/releases/flashing.md) · [版本记录](doc/releases/changelog.md)

## 项目进度

| 状态 | 内容 |
| --- | --- |
| 实板已检查 | 未绑定开机演示、六页切换、驻车归零、显示偏好重启保留。部分滚轮操作通过串口注入验证 |
| 凯风快晴实板 | 外置版默认使用 [16 MiB PSRAM](doc/bk7258-psram16-20261215/README.md)，八页加载后显示池余量约 6.80 MiB。五次复位平均 2.03 秒发完首页首帧。串口模拟滚轮完成八页切换，核对 SC7A20 实时读数和姿态归零。喷发速度重启后保留。未绑定时车速为模拟值 |
| 完整版主机模拟已检查 | ANT 与远驱绑定、掉线重试、首页图标和页面跳转 |
| 待实测 | 双设备实车连接与回连、车速标定、新外壳装配与实拍、空白板完整安装 |

## 开发资料

[主工程](code/projects/wb5e_lvgl/) · [页面与车速换算](code/projects/wb5e_lvgl/ap/ap_main.c) · [离线接口](code/projects/wb5e_lvgl/ap/bms_ble_offline.c) · [构建脚本](code/scripts/build.sh) · [外壳建模脚本](外壳/bk7258_enclosure.py) · [文档导航与早期测试](doc/README.md)

上游 SDK、工具链、本地网络配置及离线固件包不随仓库提供。星月夜使用梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp) 画作素材，详见[美术资源说明](doc/bk7258-starry-night-20261212/README.md)。
