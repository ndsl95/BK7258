# 星月夜 Scene21 渲染基准

[十步历史](../../../README.md#星月夜十步优化) · [开发技能](../../skills/README.md) · [基础包编译器](../../../code/tools/theme_compiler/README.md) · [引擎细节](../../../code/tools/theme_compiler/smooth/README.md)

2026-12-18。基准标签 `scene21-baseline` 固定公开源码、资源摘要与测量记录。目标硬件为 PCB1_2、360×360 RGB565、16 MiB PSRAM 和 16 MiB U2。后续主题复用方法，分别确定自己的画面遮罩、资源地址、内存预算和帧率目标。

## 当前默认值与历史对照

PCB1_2 的 16 MiB 星月夜双核应用默认使用 160 MHz PSRAM，前景和背景目标均为 60 FPS。无需选择性能版本。打开或关闭天空笔触均保持同一目标。前景超时仍会减少背景任务，目标值不等于实测吞吐量。

下表是用户在另一任务提供的对照结果，未附原始日志和测量窗口。本次构建未在板上复测。

| PSRAM | 背景目标 | 发屏 FPS | 中后景 FPS | 细节更新 FPS | 局部插值 Hz | 背景未就绪次数 |
|---|---:|---:|---:|---:|---:|---:|
| 120 MHz | 45 | 60.00 | 38.68 | 36.05 | 18.50 | 18 |
| 160 MHz | 45 | 59.98 | 45.01 | 40.70 | 24.62 | 0 |
| 160 MHz | 60 | 60.02 | 51.55 | 45.06 | 31.13 | 0 |

## 历史基准的六个实测窗口

每组预热约一秒、计时约十秒。CPU0 以 50 Hz 模拟车况，CPU1 合成前景，CPU2 发布纯背景。以下为最终板测的六个独立窗口。开发板使用带本地设备模块的测速构建。公开版本使用离线接口，完成编译，未上板重测。期间未接入真实控制器或 BMS。无功耗、长稳或光学帧率结论。

| 天空 | 场景 | 发屏 FPS | 背景 FPS | 天空区 ms | 外圈 ms | 后台合计 ms |
|---|---|---:|---:|---:|---:|---:|
| 开 | 城市 | 60.00 | 43.23 | 9.91 | 7.51 | 23.04 |
| 开 | 高速 | 59.98 | 38.69 | 10.92 | 7.53 | 25.37 |
| 开 | 演示 | 60.01 | 38.84 | 9.93 | 7.74 | 23.48 |
| 关 | 城市 | 60.00 | 60.00 | 3.36 | 0.34 | 7.58 |
| 关 | 高速 | 60.01 | 60.01 | 3.49 | 0.34 | 8.83 |
| 关 | 演示 | 60.00 | 60.00 | 3.55 | 0.34 | 8.22 |

[开启原始计数](data/scene21-on.txt) · [关闭原始计数](data/scene21.txt) · [前版单项对照](data/scene20-ab.txt)

`sent × 10⁶ / us` 是发屏频率，`DUAL.bg × 10⁶ / us` 是背景交接频率。背景含重复底图、局部插值和重新合成，不能解读为每秒 60 张不同月亮纹理。关闭时三轮共交接 1803 张，最长中断间隔 18.656 ms。开启时最长 21.437 ms，演示有 5 次 late。关天空后 sky 栏仍包含恢复精灵底色的时间。各线程并行，不累加前后景推算 FPS。复核数据无需板卡。

~~~sh
python code/tests/ride_bench.py doc/performance/starry-night/data/scene21-on.txt --parts
python code/tests/ride_bench.py doc/performance/starry-night/data/scene21.txt --parts
python code/tests/ride_bench.py doc/performance/starry-night/data/scene20-ab.txt --parts
~~~

Scene20 单项对照用 47 和 175 交替运行，城市平均 42.98 → 44.08，高速 39.43 → 39.56。高速最后一个窗口少采用一条样本，不把微小差异当成稳定提升。Scene21 关天空同时提高目标上限，比较整套模式的效果。不同版本之间有多处变化，不能把所有收益归给缓存。

## 从原画到缓冲区

1. 共享的 [主题源码](../../../code/projects/wb5e_lvgl/ap/themes/001-starry-night/) 生成停车图和四档运动母版。把山脊冷光、房屋窗灯和墙面反光烘在原画坐标里。区域共用图块，无法单独计时每个窗户。
2. [编译器](../../../code/tools/theme_compiler/) 计算 2×2 动态块及调色板。月亮和四颗星另取干净底片、预乘颜色和透明区间。精灵缩放的精确采样坐标由运行时计算，避免绑定离散车速档。16 个外圈相位避开刻度、文字和尖塔。
3. [后台线程](../../../code/projects/wb5e_lvgl/ap/theme_engine/background_worker.inc) 写入三张纯背景之一，完成后发布 READY。差分历史跟随物理目的缓冲区。锁住仍在读取的当前、下一和历史槽，切页丢弃旧队列。显示缓冲中的文字和指针不得进入下一次背景插值。
4. [合成代码](../../../code/projects/wb5e_lvgl/ap/theme_engine/scene.h) 按图块种类分开存放预读像素和精灵下的干净底色。关闭天空时，每个缓冲区首次恢复上方 216 行，之后仅恢复可能被精灵覆盖的范围。下方村庄继续更新。切换后清空相关历史。检查月亮缩放、四颗星边缘、刻度缺口、停车再启动和 IMU 往返。
5. 显示设置第四项切换天空，U10 交替槽 0x560 / 0x570，失败时仅本次有效。历史版本开时背景目标 45，关时 60。当前两种状态均默认 60，前景始终优先。板测已通过滚轮切换、关后重启读回和恢复开启。

## 复现和回退

从仓库根目录使用空的输出目录。验证环境为 Python 3.12、NumPy 2.5.3、Pillow 13.0、GCC、Node.js 22。不同量化库或浮点结果可能改变资源摘要。先查版本和输入，保留旧包，不放宽摘要校验。无需历史实验目录。

~~~sh
python -B code/tools/theme_compiler/compile_theme.py 1 --scene21
python -B code/tools/theme_compiler/compile_theme.py 32
python -B code/tests/theme_compiler.py
bash code/tests/check.sh
~~~

001 和 032 各检查 197 帧。001 还要通过 8 份损坏输入、刻度遮罩、196 帧新图、196 帧复用、392 帧插值、196 帧连续缩放和 60 帧开关切换。1040 帧比较压缩数据的参考输出，TAP1 量化本身有损。只有成功后才写入完整 theme.json。自定义输出时，构建与独立验证都要把 BK7258_SCENE_DIR 指向同一绝对目录。

以下命令使用当前默认值。要对照旧档位，用 BK7258_PSRAM_MHZ=120 编译测速版并在采集时显式传 --hz 45。仅更改时钟不会改变背景目标。精确复现历史版本请用 scene21-baseline 标签。

用 [现有构建流程](../../../code/README.md) 配置独立 SDK。下列命令生成离线固件，默认不编入 CPU0 模拟或实验命令。需要采集时另加 BK7258_THEME_BENCH=1，输出到独立文件。只有在已授权、无绑定且资源配套的测试板上才使用 `ride_bench.py 新日志路径 --port 实际串口`。

~~~sh
BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 \
BK7258_DUAL_PLAYER=1 bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
~~~

[三份冻结资源的长度与 SHA-256](../../../code/tools/theme_compiler/smooth/scene21.json) 是复现依据。应用固件不包含另外安装的 animation.bin、smooth.bin 和 planes.bin。板上地址见 [001 描述](../../../code/projects/wb5e_lvgl/ap/themes/001-starry-night/manifest.h)。先核对目标板的实际分区和容量，再决定是否写入。回退时一起恢复配套应用与三份资源，检查 TAP_CHECK、切页与读数。此基准不更改历史发布附件。
