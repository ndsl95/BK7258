# BK7258 项目技能索引

[星月夜 Scene21 基准、构建和回归](../performance/starry-night/scene21.md) · [十步优化摘要](../../README.md#星月夜十步优化)

按本次要交付的结果选择技能。下面的文件可直接阅读。在能加载项目技能的客户端，也可显式引用文件夹同名的技能。仅把文件放入仓库不保证客户端已自动安装。

| 用户想解决的事 | 入口 | 需要深入时 |
|---|---|---|
| 画面太乱、云朵像贴图、读数与边缘 | [round-dashboard-ui](round-dashboard-ui/SKILL.md) | [原画动效](round-dashboard-ui/references/painted-theme.md) · [姿态页](round-dashboard-ui/references/imu-attitude.md) |
| 内外圈合成、背景迟到、指针残影、DMA 交接 | [bk7258-render-engine](bk7258-render-engine/SKILL.md) | [缓冲所有权与故障注入](bk7258-render-engine/references/handoff.md) |
| Agent 从原画开发原生 C 主题 | [编辑器操作指南](../../code/tools/theme_compiler/AGENT.md) | [布局与原画](round-dashboard-ui/SKILL.md) |
| 把画面变成设备能加载的资源 | [dashboard-theme-compiler](dashboard-theme-compiler/SKILL.md) | [依赖与重建](dashboard-theme-compiler/references/rebuild.md) |
| 测帧率、看日志、比较性能与回归 | [bk7258-performance](bk7258-performance/SKILL.md) | [测量手册](bk7258-performance/references/bench.md) · [日志统计脚本](bk7258-performance/scripts/tap_report.py) |
| 新主题接入、构建开关、内存布局、开源交付 | [bk7258-firmware-architecture](bk7258-firmware-architecture/SKILL.md) | [构建矩阵与恢复](bk7258-firmware-architecture/references/delivery.md) |

## 动画加速与预读

| 需要判断的事 | 可直接使用的步骤 |
|---|---|
| 2X 时表盘 60 FPS，为什么背景还会跳 | [分项计数与对照实验](bk7258-performance/references/cache-study.md) · [预算和日志计算工具](bk7258-performance/scripts/cache_study.py) |
| 缓存要加多少，换档时哪些帧不能淘汰 | [倍率、预读与缓存所有权](bk7258-render-engine/references/tier-cache.md) |
| 能否共用 Unity、Blender 素材，如何核算 TAP1 | [母版导入、纹理格式和验收](dashboard-theme-compiler/references/texture-transfer.md) |

## 联合使用

- “天空有一圈不动”先用 UI 技能对比裸背景和前景。裸背景就静止时查编译器遮罩，裸背景正常时查渲染器覆盖顺序。
- “月亮变大时跳，旋转时顺”先隔离相位和尺寸，查视觉通道的离散档位与精灵包围框。需要量化时再选性能技能。
- “要新增另一款主题并保留性能”先查架构边界，分清通用能力和主题专用数据。按需使用 UI、编译器、渲染技能，最后做同条件对照。
- “评估现在还可以怎么改”先读代码与现有证据，不因查阅测量手册就开启设备写入或发布。

[星月夜完整技术记录](../performance/starry-night/README.md) 包含实测指标、架构图、失败尝试和下一轮验证计划。历史参数只对应当时的版本。
