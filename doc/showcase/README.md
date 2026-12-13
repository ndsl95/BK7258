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

| 主题 | 展示内容 |
| --- | --- |
| [富春山居图](pages/01.png) | 竹叶版 LVGL 主机渲染。六个页面及绑定、设置、姿态图解均为模拟数据。[定版说明](../bk7258-fuchun-20261214/RELEASE.md) |
| [星月夜](themes/starry.png) | 画作取自梵高的 [The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp)。首页使用设计预览，实际固件以[该版资源](../bk7258-starry-night-20261212/README.md)为准 |
| [神奈川冲浪里](themes/wave.png)、[蒸汽波](themes/neon.png)、[复古像素游戏](themes/pixel.png)、[吴带当风](themes/ink.png) | 表盘设计稿，暂未提供固件 |

[三主题封面](images/cover.webp)使用星月夜、富春山居图和神奈川冲浪里三套表盘贴图。这里的图片均为展示用副本。修改固件美术时，请使用各主题说明中指定的源文件。
