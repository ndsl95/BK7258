# 仪表展示与模型

[项目首页](../../README.md) · [使用图解](guide.md) · [装配与配件](../bk7258-enclosure-hardware-20261214/BK7258_外壳模型参数与配件选型指南.md)

![富春山居图仪表正面](images/front.webp)

| 后盖与支架安装位 | 侧面开孔与滚轮槽 |
| :---: | :---: |
| ![后盖中央安装位与加强筋](images/rear.webp) | ![侧面滚轮槽和接口开孔](images/ports.webp) |

## 装配演示

[10 秒循环动画](animations/assembly.gif) · [高清 MP4，1080 × 900](animations/assembly.mp4) · [静态爆炸图](images/exploded.webp) · [交互装配文件](../bk7258-enclosure-hardware-20261214/assembly_interactive.html)

整机和动画使用[原始 Blender 文件](../../外壳/BK7258_Motorcycle_Enclosure_RevC/BK7258_Enclosure_Preview.blend)中的五个独立部件渲染。动画展示分层关系，省略胶圈、螺钉和螺母。交互文件下载后用浏览器打开，可分步查看装配。

[外壳模型目录](../../外壳/BK7258_Motorcycle_Enclosure_RevC/)沿用 RevC 名称。结构版本请核对配件指南和[建模脚本](../../外壳/bk7258_enclosure.py)，主板型号为 PCB1_2。

## 主题与截图

[在项目首页浏览全部 108 套主题](../../README.md#主题图库) · [使用图解](guide.md)

主题来源指仪表界面的制作方式。首批 42 套中，项目作者手动调整了富春山居图和凯风快晴，其余 40 套由 AI 自动生成。上板状态单独记录，星月夜旧六页版、富春山居图和凯风快晴均有实板记录。截图与渲染图中的数值均为模拟数据。[星月夜全星空开发版](../starry-five/firmware/README.md#本分支的全星空开发版)单独展示，沿用编号 01。

[新增 43～108 号](round66/README.md) 包括 18 套动漫意象、6 套汽车、12 套摩托车和 30 套女性向设计。AI 使用圆屏仪表 Skill 自动实现，作者通过 Vibe Coding 反馈调整。[按编号查看历史校验](../releases/round66.md)。每套独立编译，动态首页、[主题车速指针](round66/README.md#车速指针)和[主题状态图标](round66/README.md#状态图标)已同步到运行固件。图库来自 LVGL 模拟，尚未上板。[66 张动态首页](../../README.md#新增主题)用 4 秒循环展示车速、刻度和背景变化。[离线页](round66/index.html?raw=true)可保存动图并对照原版静帧。

### 随车速变化的主题预览

[40 套交互预览与分解图](../bk7258-motion-gallery-20261214/README.md) · [36 套新动效连播](../bk7258-motion-gallery-20261214/gallery.mp4) · [七页自由布局图鉴](../bk7258-free-dials-20261214/README.md)

首页的 39 套设计预览由 AI 使用[圆屏仪表设计 Skill（`round-dashboard-ui`）](../skills/round-dashboard-ui/SKILL.md) 自动实现。项目作者通过 **Vibe Coding** 调整细节，用截图圈注和自然语言描述想要的变化，AI 据此修改布局和动效代码。以《奔马图》为例，可以对照[跑姿分解图](../bk7258-motion-gallery-20261214/horse-sky.jpg)和[绘制代码](../bk7258-motion-gallery-20261214/horse.js)，查看扬尘和飞墨如何跟随马蹄起落。

离线预览包含 01 星月夜和 39 套设计预览，沿用原主题编号。用模拟车速对照纯背景和完整仪表，观察海浪、日照、枝叶和马蹄如何随速度变化。32 富春山居图和 40 凯风快晴保留各自的手调方案。下方的实板记录与这组浏览器动效分开验证。

### 富春山居图调整前后

| 32　早期设计稿 | 32　作者手动调整后 |
| :---: | :---: |
| ![早期富春山居图，底部横向刻度](themes/gallery/32.webp) | ![富春山居图五页版，竹叶与江风随车速变化](../landscape-five/32/32.png) |

竹叶版把底部横向速度条改为右侧弧形竹叶，将电压或电量与电流集中在右侧。控制器和保护板的连接图标移到表盘下方，分别显示状态。

右图由固件的 LVGL 绘制代码在主机上逐帧渲染。[五页版](../landscape-five/README.md)增加了远山雾气、舟下水纹和芦苇。4 秒内模拟车速在 0 至 160 km/h 之间往返，挡位、灯光和电气读数使用演示数据。[首页静帧](../landscape-five/32/frames/1.png) · [旧六页预览与构建说明](../bk7258-fuchun-20261214/RELEASE.md)

### 凯风快晴的山体动效

| 40　早期设计稿 | 40　作者手动调整后 |
| :---: | :---: |
| ![早期圆盘和刻度](themes/gallery/40.webp) | ![火山版山体随模拟车速升温、喷发及回落](../landscape-five/40/40.png) |

火山版去掉圆形刻度盘，车速数字直接叠在山景上。右图与富春使用同一组模拟数据。新版把喷发速度移入显示设置，驻车状态为第 4 页。[五页操作图](../landscape-five/40/navigation.png)

旧八页版静帧可对照 [68 km/h 的山体升温](themes/kaifeng.png)和 [108 km/h 的山口喷发](../bk7258-kaifeng-20261214/vent.png)。第 7 页可[调节喷发速度](guide.md#调节喷发速度)，默认 75 km/h。第 8 页显示[驻车角度与三轴加速度](guide.md#凯风快晴的驻车姿态)。[八页预览与实板记录](../bk7258-kaifeng-20261214/RELEASE.md)

### 星月夜与其他主题

[星月夜 Scene21](../../README.md#星月夜) 的月亮和星光随车速缩放，天空笔触沿原画流动。下表为 LVGL 主机模拟，主仪表来自 Scene21，启动与驻车画面沿用五页预发布版。

| 启动与校验 | 流动星空 | 驻车姿态 |
| :---: | :---: | :---: |
| ![启动进度与金色日轮](../starry-five/firmware/startup.png) | ![星月夜首页模拟加减速](../starry-five/firmware/scene21.webp) | ![星月夜模拟横倾与俯仰](../starry-five/firmware/attitude.png) |

旧六页版已有实板记录。画作取自梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp)。旧版固件资源见[星月夜说明](../bk7258-starry-night-20261212/README.md)。

| 六页设计长图 | 对照方式 |
| --- | --- |
| [01–18　风格主题](themes/01-18.webp) | 从星月夜到纪念碑谷，共 108 个页面 |
| [19–42　名画主题](themes/19-42.webp) | 从睡莲到风神雷神图，共 144 个页面。长图内从 01 重新编号，长图编号加 18 即为首页编号，如长图 14 为首页 32 富春山居图 |

长图记录六页布局的设计阶段。首页图库的 39 套预览由随速动效交互页导出为 360 × 360 的循环 APNG。每张用 4 秒演示加速和减速。原编号的静态 WebP 仍保留在[图鉴目录](themes/gallery/)。早期的[神奈川冲浪里](themes/wave.png)、[蒸汽波](themes/neon.png)、[复古像素游戏](themes/pixel.png)、[吴带当风](themes/ink.png)预览仍可单独查看。

[三主题封面](images/cover.webp)使用星月夜、富春山居图和神奈川冲浪里三套表盘贴图。这里的图片均为展示用副本。修改固件美术时，请使用各主题说明中指定的源文件。

## 预览水印

使用 [Agent 原生主题流程](../../code/tools/theme_compiler/AGENT.md) 时，`preview` 和 `build` 都会在写入清单前给预览 PNG 和动态 WebP 加上 **© ndsl95**。星月夜首图、五页截图、姿态动画、两批图库的 APNG 以及主题编译器导出的 GIF 也在编码时加印。重复执行同一命令会从原始帧重新生成。请保留干净的原画、RGB565 帧与 MP4，不要将成品回填为输入。

[透明署名图](../../code/tools/theme_compiler/ndsl95.png) 由 Pillow、Sharp 和 FFmpeg 共用，无需安装字体。水印只用于展示文件。自定义导出器在保存前对原始图调用一次 [signed](../../code/tools/theme_compiler/preview_watermark.py)，拼图直接使用已署名的单页。新主题的固件素材仍从源工程生成。

在仓库根目录运行以下命令。装配动画使用 FFmpeg 从原片导出 480 × 400、12 帧/秒的循环 GIF。静态渲染图可指定原件与输出路径。

```bash
python3 -B doc/showcase/export.py
python3 -B doc/showcase/export.py build/render/front.png doc/showcase/images/front.webp
python3 -B code/tests/preview_watermark.py
```

[星月夜导出](../starry-five/firmware/README.md#scene21-主干预览) 可设置 `ROUND_PREVIEW_DIR` 另存结果。[图库动图](../round66-motion/README.md) 用 `ROUND_APNG_DIR` 指定输出目录。更新前检查图标、读数、透明圆角和循环时长。
