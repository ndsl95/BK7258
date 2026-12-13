# BK7258 电摩圆屏仪表

一块 1.8 英寸圆屏，一个滚轮。骑行页显示车速、挡位和电池状态，翻页可查单体电压、温度与故障。通过蓝牙分别连接 **蚂蚁 ANT 保护板**和**远驱 FarDriver 控制器**。

[上手](#快速上手) · [功能](#六个页面) · [主题](#主题图库) · [装配](#装配动画) · [固件](#固件与烧录) · [进度](#项目进度)

![三款圆屏仪表的 Blender 渲染，左起为星月夜、富春山居图、神奈川冲浪里](doc/showcase/images/cover.webp)

*左起为星月夜、富春山居图、神奈川冲浪里。整机为模型渲染，屏幕使用模拟数据。*

## 快速上手

以下操作以 **PCB1_2 · 富春山居图竹叶版**为例。已烧录的仪表可直接操作，首次制作请先看[硬件与固件要求](doc/releases/flashing.md)。

> **开机后车速自己变化？** 两台设备均未绑定时，首页会自动演示。绑定任一设备后演示停止。演示读数不能用作行车数据。

1. **转动滚轮翻页。** 第 3 页连接 ANT 保护板，第 4 页连接远驱控制器。两台设备分别绑定。
2. **短按进入选择。** 转到搜索按钮，短按执行。从列表选中自己的设备，再选「连接并绑定」。长按约 0.7 秒后松开可退出选择。
3. **回首页查看连接。** 左下角是控制器，右下角是保护板。绿勾表示在线，红点表示连接中或等待重试，红叉表示未绑定或连接失败。
4. **切换电压或电量。** 第 6 页短按，转动切换，再短按保存。长按取消。未选中时长按回首页。

[图解绑定、重连和驻车归零](doc/showcase/guide.md) · [查看三种连接图标](doc/bk7258-fuchun-20261214/link.png)

## 六个页面

| 01　行车仪表 | 02　电池保护板 | 03　保护板连接 |
| :---: | :---: | :---: |
| ![行车仪表](doc/showcase/pages/01.png) | ![电芯详情](doc/showcase/pages/02.png) | ![保护板连接](doc/showcase/pages/03.png) |
| 车速、挡位、电流、电压或电量 | 总压、单体电压、最大压差 | 搜索或解绑 ANT |
| **04　控制器连接** | **05　温度与故障** | **06　显示设置** |
| ![远驱控制器连接](doc/showcase/pages/04.png) | ![温度与故障](doc/showcase/pages/05.png) | ![显示设置](doc/showcase/pages/06.png) |
| 远驱转速、连接与解绑 | 查看温度和故障，短按进驻车姿态 | 切换首页读数并保存 |

**车速由远驱转速估算**，当前按 90/100-18 轮胎和 4.7∶1 减速比换算。其他配置需重新标定。蓝牙在线与重连仍待实车验证，驻车姿态仅供静止时参考。

## 主题图库

每个固件对应一套主题。前两套已有实板记录，另外四套为界面设计预览。更换主题需要匹配的固件和资源。

| [富春山居图](doc/bk7258-fuchun-20261214/RELEASE.md) | [星月夜](doc/bk7258-starry-night-20261212/README.md) | 神奈川冲浪里 |
| :---: | :---: | :---: |
| ![富春山居图竹叶版](doc/showcase/pages/01.png) | ![星月夜设计预览](doc/showcase/themes/starry.png) | ![神奈川冲浪里设计预览](doc/showcase/themes/wave.png) |
| **蒸汽波** | **复古像素游戏** | **吴带当风** |
| ![蒸汽波霓虹表盘](doc/showcase/themes/neon.png) | ![复古像素表盘](doc/showcase/themes/pixel.png) | ![吴带当风水墨表盘](doc/showcase/themes/ink.png) |

[主题与图片说明](doc/showcase/README.md) · [星月夜交互预览文件](doc/bk7258-starry-night-20261212/preview.html)（下载后用浏览器打开）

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

适用主板为 [RevC_JLC · PCB1_2](doc/revc-jlc-20261128/README.md)，使用 LC-OPEN-BK7258-MOD、ST77916 圆屏（360 × 360，QSPI1）和 LVGL 9。两套主题都依赖 U2 外部 NOR 的共用字库。

| 主题 | 当前可用资料 | 固件包 |
| --- | --- | --- |
| 富春山居图 · 竹叶版 | [源码构建与实板记录](doc/bk7258-fuchun-20261214/RELEASE.md) | 已离线归档，尚未发布 |
| 星月夜 | [主题资源](doc/bk7258-starry-night-20261212/README.md) · [分步安装](doc/bk7258-starry-deploy-20261212/README.md) | 历史包已归档，尚未发布 |

[版本与校验清单](doc/releases/README.md) · [编译与烧录说明](doc/releases/flashing.md) · [版本记录](doc/releases/changelog.md)

## 项目进度

| 状态 | 内容 |
| --- | --- |
| 实板已检查 | 未绑定开机演示、六页切换、驻车归零、显示偏好重启保留。部分滚轮操作通过串口注入验证 |
| 主机模拟已检查 | ANT 与远驱绑定、掉线重试、首页图标和页面跳转 |
| 待实测 | 双设备实车连接与回连、车速标定、新外壳装配与实拍、空白板完整安装 |

## 开发资料

[主工程](code/projects/wb5e_lvgl/) · [页面与车速换算](code/projects/wb5e_lvgl/ap/ap_main.c) · [蓝牙逻辑](code/projects/wb5e_lvgl/ap/bms_ble.c) · [构建脚本](code/scripts/build.sh) · [外壳建模脚本](外壳/bk7258_enclosure.py) · [文档导航与早期测试](doc/README.md)

上游 SDK、工具链、本地网络配置及离线固件包不随仓库提供。星月夜使用梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp) 画作素材，详见[美术资源说明](doc/bk7258-starry-night-20261212/README.md)。
