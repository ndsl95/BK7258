# 原生主题工程 · API 1

[Agent 操作步骤](../code/tools/theme_compiler/AGENT.md) · [工坊页面](../code/tools/theme_compiler/theme.html) · [固件架构技能](../doc/skills/bk7258-firmware-architecture/SKILL.md)

| 工程 | 源画目录 | 适用范围 |
|---|---|---|
| [032 富春山居图](032-fuchun/theme.c) | [32](../doc/round66/assets/32) | 手调的留白、墨字、竹叶刻度、薄雾与水纹 |
| [040 凯风快晴](040-kaifeng/theme.c) | [40](../doc/round66/assets/40) | 手调的非居中车速与火山动效 |
| [001 星月夜](001-starry-night/theme.c) | [1](../doc/round66/assets/1) | 预渲染、双核缓存与贴图播放 |

project.json 只声明接口版本和基准编号。模拟器、安装程序和应用编译器使用同一份素材。参考工程直接读取 Git 仓库的源画。新建 032 / 040 分支工程时复制素材到工程自己的 assets/。001 绑定原始数据及预烘焙动画，不接受直接换图。

## C 接口

每个工程的 theme.c 在编译时引入 LVGL 所在的 C 翻译单元。由 pack_round66.py 写入独立构建目录，不修改公共源文件。保留三个函数签名。

- project_paint 在共用车速、灯光和告警之前执行。返回 true 表示已绘制背景特效与刻度，false 使用基准效果。可用 speed、phase、elapsed、vent_speed() 和绘图函数，如 stroke、disc、mix、putpixel。角度与周期参照现有 C 代码。001 双核模式由播放器接管背景。
- project_home 返回 false 时由共用首页继续绘制，返回 true 时必须自行绘制车速、单位、灯光、读数、链路与告警。可调用 home() 后叠加自己的代码。不要覆盖关键读数。001 需保留播放器提交和 HUD 路径。
- project_underlay(screen) 在辅助页背景之后、共用文字和控件之前执行。页面常量见 [navigation.h](../code/projects/wb5e_lvgl/ap/ui/five_page/navigation.h)，主导航仍由共用代码管理。

把速度视作可抖动、可突然归零的数据，保留缺失值处理。图层裁剪到 360 × 360。不要在逐帧回调里读盘、等待网络或分配大块内存。

## 静态素材

home.png 为 360²。scene.png 为 456²，中心画面与首页对齐。page.png、boot.png 为 240²。nums.png 为 820 × 100 的横排 0–9 透明数字图。signals.rgb 是对应的原生图标表。theme.json 是既有打包器的静态参数，保留基准 ID。032 竹叶使用 24 个路径点，040 的火山代码有专属位置，替换完整构图时一并重写相关 C。原生代码与这些资源编译配对，不能经 HTTP 加载任意 C。

预览与编译流程由 [agent.py](../code/tools/theme_compiler/agent.py) 调度。[simulator.py](../code/tools/theme_compiler/simulator.py) 调用 LVGL 主机模型捕获 RGB565 帧，编译沿用 code/scripts/build.sh。新增与仓库已有功能重复的代码前，先查 [公共引擎](../code/projects/wb5e_lvgl/ap/theme_engine/) 和 [已有主题算法](../code/projects/wb5e_lvgl/ap/themes/)。
