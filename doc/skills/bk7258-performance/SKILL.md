---
name: bk7258-performance
description: 分析 BK7258 仪表的 TAP_RESULT、DUAL、JITTER、QPROBE、PSRAM 日志，核算分档缓存预算、比较动画倍率与预读命中，规划可复现实机 A/B、拆分 CPU 与 DMA 等待，区分原始帧、插值、发屏和可见卡顿。仅需代码评估时使用既有证据。
---

# BK7258 仪表性能测试

用真实计数回答性能问题。先看现有日志，确认板型、资源、速度轨迹、测试固件、页面和时间窗口。仅评估现状时不需要刷板。缺少可比记录就说明缺口，区分实测、推算与目标。

## 其他主题如何评估动画倍率与预读

先看[缓存预算与实板对照](references/cache-study.md)。用[离线工具](scripts/cache_study.py)的 `budget` 计算单档、全档和扩容后的显示内存，用 `report` 复算 Scene21 的 ANIM_RATE 窗口。保留慢帧和输入序号缺口。

- 对照时只改变美术相位的时间步长，保留真实输入、缩放滤波和发屏节拍。重放相同轨迹，交换测试顺序，同时记录倍率、素材档位、缓存未命中和局部更新率。对沿用 Scene21 计数定义的主题，用 (unique + blended) / 秒估算局部更新，不能从整屏 FPS 推断笔触是否连贯。
- 先算每个循环有多少非常驻帧。若每圈都重读它们，所需有效带宽约为非常驻帧数 × 每帧字节数 / 周期秒数。另计跨档、读重试与总线竞争。Scene21 最高档有 64 帧，其中 32 帧常驻，原有 24 个轮换槽，扩容后有 40 个。满幅 2X 每圈约 1.33 秒，按每圈重读 32 帧估算约 0.75 MB/s。原版补齐单档需 8 × 31,440 字节。现版多留 8 槽供跨档使用，优先淘汰其他档中未锁定且不在预读窗口的帧。见[对照记录](../../performance/starry-night/scene21.md#动画倍率与缓存扩容)。
- 先用不同读延迟比较预读距离。保护当前帧、插值邻帧和在用缓冲，扩大窗口时同步检查请求数组容量。先验证目标场景与内存余量，同时列出其他轨迹的退化，按项目优先级决定是否改默认值。接手其他主题时按该主题清单重算，不照搬槽数或阈值。

## 复算 Scene21 与定位掉帧

当前 16 MiB 星月夜双核应用默认 160 MHz，背景目标 60 FPS。ride_bench.py 的 --hz 默认也是 60。历史记录可能使用 120 MHz 和 45 FPS。区分发屏、背景交接、动画细节和插值四项频率。

比较首页复制策略时查看 [Scene21 对照表](../../performance/starry-night/scene21.md)。新版默认 tap 78，CPU2 先画外圈，使用 8 KiB 片内暂存、局部预解码和收紧的 DMA2D 分段。tap 60 关闭局部预解码，tap 40 对应原 tap 25。三组均由 CPU1 绘制月亮，同时由 DMA2D 复制下方背景。复核 BUS 字段，三组 cfg 依次为 29、25、0，PCB1_2 默认 channel=1033。channel=0 不可作为显示 DMA 调参依据。tap 9 是 CPU2 全部绘制星月的圆屏复制基准，tap 2 保留为提前复制基准。比较分核时使用 9、22 至 26，解限时各加 10。tap 27 仅测试月亮与最小两颗星并行，保持 60 FPS 节拍。复测用 RIDE_CPU 确认 CPU0 和 50 Hz，分开检查 RIDE_TX.failed、RIDE_POWER.gaps、CADENCE.two 和 CADENCE.skip。SPRITES.avg_us 包含在前景 scene 中，不能重复累加。解限模式 12、15、17 至 21 和 32 至 36 每窗 5 秒，对齐限帧窗口时用同一轨迹的两个偏移量。检查 CACHE.misses 和 DUAL.blended，避免发屏加快却丢失天空细节。TRACE 从绘制开始计时，INPUT_IRQ 从 UI 速度值变化计时，两者都止于匹配缓冲的传输完成中断。记录样本数，区分各窗口分位数的均值与全体样本分位数。

先用 `python code/tests/ride_bench.py doc/performance/starry-night/data/scene21-on.txt --parts`，再对照 scene21.txt。按 SKY_PREF.enabled、实际 hz、RIDE_STATS.mode 和 OPTIONS 分组。核对 rx、used、gaps 和 late，保留异常窗口。区分受目标限制和算力不足，关天空同时改上限时只能比较整套模式。SKY_TIME 的 fresh、copy、blend、hit、parked 按帧互斥，clean 包含在 sky 中。

[Scene21 实例与回归数据](../../performance/starry-night/scene21.md)

## 复算已有记录

从仓库根目录运行以下只读脚本，日志参数可以替换成同格式的新记录。它不打开串口。

```sh
python doc/skills/bk7258-performance/scripts/tap_report.py doc/performance/starry-night/data/scene2.txt
```

输入为一个启动周期内连续的双核 TAP 测量片段，包含 TAP_RESULT、DUAL、CACHE 和对应 TAP_DONE。切页、重启、串口溢出、被截断的窗口要单独排查，不能把错误行删除后继续报告成功。显示为短横的列表示缺少指标或分母为零。旧版 unique 可能计请求编号，先核对当时的统计代码。

## 规划测量

1. 把目标写成可以观测的量。显示吞吐看完成发屏的 sent，背景交接看 bg，源图变化看 unique。分析抖动需要间隔分布或高速录像，平均 FPS 不足以判断。
2. 有板测授权时才控制设备。记录原演示倍率与页面。确认是隔离的测试板，核实对应应用开启了测速命令。确认 TAP_CHECK mismatch=0、ready=1、live=1、test=0，关闭会干扰绘制的监视层。使用相同连接、背光和输入轨迹。
3. 按 [测量与归因](references/bench.md) 采集。先固定基线，再一次改一项。回到原配置重测，分开汇报冷、热缓存和压力场景。操作结束恢复演示倍率与页面。
4. 输出逐轮原始计数、时长、汇总、异常和验证范围。性能改善伴随画质损失、CPU 转移或空间代价时，同表列出。项目实测样本见 `doc/performance/starry-night/benchmarks.md`。
