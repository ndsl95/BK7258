# BK7258 电摩圆屏仪表

一块 1.8 英寸圆屏，一个滚轮。公开源码保留仪表界面、主题、驻车姿态和显示设置。
**蚂蚁 ANT 保护板和远驱 FarDriver 控制器的蓝牙连接及协议实现因为是个人反编译官方APK实现,所以不方面公开.不过手搓锂电池常用ANT JK保护板其实在网上具有公开得协议.至于SIF一线通,可以参考本人的SIF项目,也可以用逻辑分析仪自己抓取.不过个人抓取得控制器是远驱72530(蓝徳应该也可以用),如果你的车是原厂控制器,协议可能会有具体区别,建议自己回去验证**

[上手](#快速上手) · [功能](#仪表页面) · [108 套主题](#主题图库) · [新增 66 套](#新增主题) · [装配](#装配动画) · [固件](#固件与烧录) · [进度](#项目进度)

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

| 主题分类 | 点击分类查看仪表 |
| --- | --- |
| 首批 42 套 | [已上板 3](#已上板的三套主题) · [风格设计 17](#风格设计) · [名画设计 22](#名画设计) |
| 新增 36 套 | [经典动漫 18](#经典动漫) · [汽车品牌 6](#汽车品牌) · [摩托车品牌 12](#摩托车品牌) |
| 女性向 30 套 | [花卉与自然 6](#花卉与自然) · [轻奢珠宝 6](#轻奢珠宝) · [可爱治愈 6](#可爱治愈) · [国风雅韵 6](#国风雅韵) · [酷飒女性 6](#酷飒女性) |

**首批 42 套主题中，富春山居图和凯风快晴由项目作者手动调整，其余 40 套由 AI 自动生成。** 其中富春山居图、凯风快晴和星月夜已有实板记录。新增的 [43～108 号主题](doc/showcase/round66/README.md) 已分别编译并完成 LVGL 主机模拟，尚未上板。每个固件对应一套主题，换主题需要配套的固件和资源。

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

每套主题对应一份独立运行固件。车速驱动指针、刻度带与背景，转向、远近光和两端连接图标也随主题变化。动图由固件的 LVGL 绘制代码在主机上生成，尚未上板或实车验证。

[查看八页图鉴和原图下载](doc/showcase/round66/README.md) · [下载离线预览页](doc/showcase/round66/index.html?raw=true)（约 69 MiB，保存后用浏览器打开）

[经典动漫 18](#经典动漫) · [汽车品牌 6](#汽车品牌) · [摩托车品牌 12](#摩托车品牌) · [女性向设计 30](#女性向设计)

#### 经典动漫

43～60 号 · [主页面](doc/showcase/round66/sheets/43-60-main.webp) · [扩展页](doc/showcase/round66/sheets/43-60-extra.webp) · [返回分类](#主题图库)

| 43<br>幽灵公主 | 44<br>宝可梦 | 45<br>星际牛仔 |
| :---: | :---: | :---: |
| ![43 幽灵公主行车首页](doc/showcase/round66/home/43.png) | ![44 宝可梦行车首页](doc/showcase/round66/home/44.png) | ![45 星际牛仔行车首页](doc/showcase/round66/home/45.png) |
| **46<br>头文字 D** | **47<br>数码宝贝** | **48<br>海贼王** |
| ![46 头文字 D行车首页](doc/showcase/round66/home/46.png) | ![47 数码宝贝行车首页](doc/showcase/round66/home/47.png) | ![48 海贼王行车首页](doc/showcase/round66/home/48.png) |
| **49<br>千与千寻** | **50<br>火影忍者** | **51<br>钢之炼金术师** |
| ![49 千与千寻行车首页](doc/showcase/round66/home/49.png) | ![50 火影忍者行车首页](doc/showcase/round66/home/50.png) | ![51 钢之炼金术师行车首页](doc/showcase/round66/home/51.png) |
| **52<br>死神** | **53<br>死亡笔记** | **54<br>天元突破** |
| ![52 死神行车首页](doc/showcase/round66/home/52.png) | ![53 死亡笔记行车首页](doc/showcase/round66/home/53.png) | ![54 天元突破行车首页](doc/showcase/round66/home/54.png) |
| **55<br>进击的巨人** | **56<br>你的名字。** | **57<br>鬼灭之刃** |
| ![55 进击的巨人行车首页](doc/showcase/round66/home/55.png) | ![56 你的名字。行车首页](doc/showcase/round66/home/56.png) | ![57 鬼灭之刃行车首页](doc/showcase/round66/home/57.png) |
| **58<br>咒术回战** | **59<br>间谍过家家** | **60<br>葬送的芙莉莲** |
| ![58 咒术回战行车首页](doc/showcase/round66/home/58.png) | ![59 间谍过家家行车首页](doc/showcase/round66/home/59.png) | ![60 葬送的芙莉莲行车首页](doc/showcase/round66/home/60.png) |

#### 汽车品牌

汽车和摩托车仪表的指针、色条与数字都显示车速，保留控制器报告的 P、1、2、3 状态。

61～66 号 · [主页面](doc/showcase/round66/sheets/61-66-main.webp) · [扩展页](doc/showcase/round66/sheets/61-66-extra.webp) · [返回分类](#主题图库)

| 61<br>宝马 | 62<br>奥迪 | 63<br>梅赛德斯-奔驰 |
| :---: | :---: | :---: |
| ![61 宝马行车首页](doc/showcase/round66/home/61.png) | ![62 奥迪行车首页](doc/showcase/round66/home/62.png) | ![63 梅赛德斯-奔驰行车首页](doc/showcase/round66/home/63.png) |
| **64<br>阿斯顿·马丁** | **65<br>柯尼塞格** | **66<br>兰博基尼** |
| ![64 阿斯顿·马丁行车首页](doc/showcase/round66/home/64.png) | ![65 柯尼塞格行车首页](doc/showcase/round66/home/65.png) | ![66 兰博基尼行车首页](doc/showcase/round66/home/66.png) |

#### 摩托车品牌

色块按车速填满刻度带。宝马摩托保留左侧爬升段，顶部刻度水平排列。阿普利亚以 80 km/h 为中点，左右两端等高。

67～78 号 · [主页面](doc/showcase/round66/sheets/67-78-main.webp) · [扩展页](doc/showcase/round66/sheets/67-78-extra.webp) · [返回分类](#主题图库)

| 67<br>本田 | 68<br>雅马哈 | 69<br>铃木 |
| :---: | :---: | :---: |
| ![67 本田行车首页](doc/showcase/round66/home/67.png) | ![68 雅马哈行车首页](doc/showcase/round66/home/68.png) | ![69 铃木行车首页](doc/showcase/round66/home/69.png) |
| **70<br>川崎** | **71<br>春风** | **72<br>钱江** |
| ![70 川崎行车首页](doc/showcase/round66/home/70.png) | ![71 春风行车首页](doc/showcase/round66/home/71.png) | ![72 钱江行车首页](doc/showcase/round66/home/72.png) |
| **73<br>凯越** | **74<br>升仕** | **75<br>宝马摩托** |
| ![73 凯越行车首页](doc/showcase/round66/home/73.png) | ![74 升仕行车首页](doc/showcase/round66/home/74.png) | ![75 宝马摩托行车首页](doc/showcase/round66/home/75.png) |
| **76<br>杜卡迪** | **77<br>阿普利亚** | **78<br>KTM** |
| ![76 杜卡迪行车首页](doc/showcase/round66/home/76.png) | ![77 阿普利亚行车首页](doc/showcase/round66/home/77.png) | ![78 KTM行车首页](doc/showcase/round66/home/78.png) |

#### 女性向设计

[花卉与自然 6](#花卉与自然) · [轻奢珠宝 6](#轻奢珠宝) · [可爱治愈 6](#可爱治愈) · [国风雅韵 6](#国风雅韵) · [酷飒女性 6](#酷飒女性)

##### 花卉与自然

79～84 号 · [主页面](doc/showcase/round66/sheets/79-84-main.webp) · [扩展页](doc/showcase/round66/sheets/79-84-extra.webp) · [返回分类](#主题图库)

| 79<br>樱花物语 | 80<br>蓝色妖姬 | 81<br>蝴蝶花园 |
| :---: | :---: | :---: |
| ![79 樱花物语行车首页](doc/showcase/round66/home/79.png) | ![80 蓝色妖姬行车首页](doc/showcase/round66/home/80.png) | ![81 蝴蝶花园行车首页](doc/showcase/round66/home/81.png) |
| **82<br>莫奈花园** | **83<br>向日葵** | **84<br>蒲公英** |
| ![82 莫奈花园行车首页](doc/showcase/round66/home/82.png) | ![83 向日葵行车首页](doc/showcase/round66/home/83.png) | ![84 蒲公英行车首页](doc/showcase/round66/home/84.png) |

##### 轻奢珠宝

85～90 号 · [主页面](doc/showcase/round66/sheets/85-90-main.webp) · [扩展页](doc/showcase/round66/sheets/85-90-extra.webp) · [返回分类](#主题图库)

| 85<br>玫瑰金 | 86<br>钻石之心 | 87<br>翡翠之恋 |
| :---: | :---: | :---: |
| ![85 玫瑰金行车首页](doc/showcase/round66/home/85.png) | ![86 钻石之心行车首页](doc/showcase/round66/home/86.png) | ![87 翡翠之恋行车首页](doc/showcase/round66/home/87.png) |
| **88<br>珍珠贝母** | **89<br>黑金山茶花** | **90<br>蒂芙尼蓝** |
| ![88 珍珠贝母行车首页](doc/showcase/round66/home/88.png) | ![89 黑金山茶花行车首页](doc/showcase/round66/home/89.png) | ![90 蒂芙尼蓝行车首页](doc/showcase/round66/home/90.png) |

##### 可爱治愈

91～96 号 · [主页面](doc/showcase/round66/sheets/91-96-main.webp) · [扩展页](doc/showcase/round66/sheets/91-96-extra.webp) · [返回分类](#主题图库)

| 91<br>奶油小熊 | 92<br>猫咪日记 | 93<br>草莓蛋糕 |
| :---: | :---: | :---: |
| ![91 奶油小熊行车首页](doc/showcase/round66/home/91.png) | ![92 猫咪日记行车首页](doc/showcase/round66/home/92.png) | ![93 草莓蛋糕行车首页](doc/showcase/round66/home/93.png) |
| **94<br>水蜜桃** | **95<br>兔子小姐** | **96<br>云朵乐园** |
| ![94 水蜜桃行车首页](doc/showcase/round66/home/94.png) | ![95 兔子小姐行车首页](doc/showcase/round66/home/95.png) | ![96 云朵乐园行车首页](doc/showcase/round66/home/96.png) |

##### 国风雅韵

97～102 号 · [主页面](doc/showcase/round66/sheets/97-102-main.webp) · [扩展页](doc/showcase/round66/sheets/97-102-extra.webp) · [返回分类](#主题图库)

| 97<br>敦煌飞天 | 98<br>凤冠霞帔 | 99<br>青花瓷 |
| :---: | :---: | :---: |
| ![97 敦煌飞天行车首页](doc/showcase/round66/home/97.png) | ![98 凤冠霞帔行车首页](doc/showcase/round66/home/98.png) | ![99 青花瓷行车首页](doc/showcase/round66/home/99.png) |
| **100<br>月下桂花** | **101<br>江南油纸伞** | **102<br>金鱼戏莲** |
| ![100 月下桂花行车首页](doc/showcase/round66/home/100.png) | ![101 江南油纸伞行车首页](doc/showcase/round66/home/101.png) | ![102 金鱼戏莲行车首页](doc/showcase/round66/home/102.png) |

##### 酷飒女性

103～108 号 · [主页面](doc/showcase/round66/sheets/103-108-main.webp) · [扩展页](doc/showcase/round66/sheets/103-108-extra.webp) · [返回分类](#主题图库)

| 103<br>黑粉赛车 | 104<br>紫罗兰赛博 | 105<br>烈焰玫瑰 |
| :---: | :---: | :---: |
| ![103 黑粉赛车行车首页](doc/showcase/round66/home/103.png) | ![104 紫罗兰赛博行车首页](doc/showcase/round66/home/104.png) | ![105 烈焰玫瑰行车首页](doc/showcase/round66/home/105.png) |
| **106<br>冰雪女王** | **107<br>星空独角兽** | **108<br>暗夜黑猫** |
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

## 固件与烧录

适用主板为 [RevC_JLC · PCB1_2](doc/revc-jlc-20261128/README.md)，使用 LC-OPEN-BK7258-MOD、ST77916 圆屏（360 × 360，QSPI1）和 LVGL 9。富春山居图和星月夜需要 U2 共用字库。新版凯风快晴使用独立字形，外置版需先安装配套资源。

| 主题 | 当前可用资料 | 固件包 |
| --- | --- | --- |
| 富春山居图 · 竹叶版 | [源码构建与实板记录](doc/bk7258-fuchun-20261214/RELEASE.md) | 已离线归档，尚未发布 |
| 凯风快晴 · 火山版 | [八页预览](doc/bk7258-kaifeng-20261214/RELEASE.md) · [启动动画与外置资源实测](doc/bk7258-kaifeng-nor-20261215/README.md) | 已上板，尚未发布 |
| 星月夜 | [主题资源](doc/bk7258-starry-night-20261212/README.md) · [分步安装](doc/bk7258-starry-deploy-20261212/README.md) | 历史包已归档，尚未发布 |
| 43～108 号 | [八页图鉴与状态对照](doc/showcase/round66/README.md) | 已本地编译，尚未上板或发布 |

[版本与校验清单](doc/releases/README.md) · [编译与烧录说明](doc/releases/flashing.md) · [版本记录](doc/releases/changelog.md)

## 项目进度

| 状态 | 内容 |
| --- | --- |
| 实板已检查 | 未绑定开机演示、六页切换、驻车归零、显示偏好重启保留。部分滚轮操作通过串口注入验证 |
| 凯风快晴实板 | 外置版默认使用 [16 MiB PSRAM](doc/bk7258-psram16-20261215/README.md)，八页加载后显示池余量约 6.80 MiB。五次复位平均 2.03 秒发完首页首帧。串口模拟滚轮完成八页切换，核对 SC7A20 实时读数和姿态归零。喷发速度重启后保留。未绑定时车速为模拟值 |
| 完整版主机模拟已检查 | ANT 与远驱绑定、掉线重试、首页图标和页面跳转 |
| 新增 66 套主题 | 已编译 66 份独立运行固件，完成动态首页与状态图标的 LVGL 模拟，待实板验证 |
| 待实测 | 双设备实车连接与回连、车速标定、新外壳装配与实拍、空白板完整安装 |

## 开发资料

[主工程](code/projects/wb5e_lvgl/) · [页面与车速换算](code/projects/wb5e_lvgl/ap/ap_main.c) · [离线接口](code/projects/wb5e_lvgl/ap/bms_ble_offline.c) · [构建脚本](code/scripts/build.sh) · [外壳建模脚本](外壳/bk7258_enclosure.py) · [文档导航与早期测试](doc/README.md)

上游 SDK、工具链、本地网络配置及离线固件包不随仓库提供。星月夜使用梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp) 画作素材，详见[美术资源说明](doc/bk7258-starry-night-20261212/README.md)。
