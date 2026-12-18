# 001 星月夜

[双核播放和板测](../../../../../tools/theme_compiler/smooth/README.md)采用本目录的 manifest.h，运行模块位于公共 theme_engine。

[电脑端预渲染、播放器与验证](../../../../../tools/theme_compiler/README.md) · 挂载背景包后由播放器合成画面，车速与仪表继续实时绘制。

[资源与坐标](../../../../../../doc/round66/assets/1/) · [交互预览](../../../../../../doc/starry-five/index.html) · [编译与验证](../../../../../README.md)

- [motion.c](motion.c) 实现 [motion.h](motion.h) 的两个 RGB565 接口。传入两个独立的 360 × 360 缓冲区。先复制底图，再绘制背景，最后由界面层叠加刻度、速度、读数和告警。相位单位为周期，强度范围为 0 到 1。
- [dial.h](dial.h) 连接开机画面与刻度。[readings.h](readings.h) 负责电压、SOC 和电流排版。两者仍依赖公共渲染器的绘图函数。
- [flow.cjs](../../../../../../doc/starry-five/flow.cjs) 描述笔触、位移网格、山脊、窗格与墙面。从仓库根目录运行 `node doc/starry-five/build.cjs` 同步生成 `generated/flow.inc` 和离线网页。不要单独手改生成表。网页需要 Node.js 与 sharp。
- 运行 `bash code/tests/check.sh` 快速检查，再运行 `python3 code/scripts/theme_catalog.py check 1` 验证完整界面。动效变化时核对月亮、刻度边缘、km/h、教堂尖塔和断数恢复。

### 天空笔触开关

双核播放器的「设置菜单 → 显示设置 → 天空笔触」默认开启。点按或滚轮短按切换。16 MiB PCB1_2 仪表应用默认使用 160 MHz PSRAM。天空笔触开关只改变画面，背景目标均为 60 FPS。前景优先保护仍有效，各个动画会按各自的时间轴更新。关闭后，上方 216 行使用驻车底图，外圈上半部也随之静止。月亮和四颗星仍独立缩放和转动，下方山脉、村庄以及前景仪表保持更新。保存沿用显示偏好机制，U10 地址 0x560 与 0x570 交替存放 SKY1，已有其他数据的槽不会被覆盖，写入失败时仅本次生效。无需更新外置动画资源。
