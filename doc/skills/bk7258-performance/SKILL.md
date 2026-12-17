---
name: bk7258-performance
description: 分析 BK7258 仪表的 TAP_RESULT、DUAL、JITTER、QPROBE、PSRAM 日志，规划可复现实机 A/B、拆分 CPU 与 DMA 等待，区分原始帧、插值、发屏和可见卡顿。仅需代码评估时使用既有证据。
---

# BK7258 仪表性能测试

用真实计数回答性能问题。先看现有日志，确认板型、资源、速度轨迹、测试固件、页面和时间窗口。仅评估现状时不需要刷板。缺少可比记录就说明缺口，区分实测、推算与目标。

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
