# 001 星月夜

[资源与坐标](../../../../../../doc/round66/assets/1/) · [交互预览](../../../../../../doc/starry-five/index.html) · [编译与验证](../../../../../README.md)

- [motion.c](motion.c) 实现 [motion.h](motion.h) 的两个 RGB565 接口。传入两个独立的 360 × 360 缓冲区。先复制底图，再绘制背景，最后由界面层叠加刻度、速度、读数和告警。相位单位为周期，强度范围为 0 到 1。
- [dial.h](dial.h) 连接开机画面与刻度。[readings.h](readings.h) 负责电压、SOC 和电流排版。两者仍依赖公共渲染器的绘图函数。
- [flow.cjs](../../../../../../doc/starry-five/flow.cjs) 描述笔触、位移网格、山脊、窗格与墙面。从仓库根目录运行 `node doc/starry-five/build.cjs` 同步生成 `generated/flow.inc` 和离线网页。不要单独手改生成表。网页需要 Node.js 与 sharp。
- 运行 `bash code/tests/check.sh` 快速检查，再运行 `python3 code/scripts/theme_catalog.py check 1` 验证完整界面。动效变化时核对月亮、刻度边缘、km/h、教堂尖塔和断数恢复。
