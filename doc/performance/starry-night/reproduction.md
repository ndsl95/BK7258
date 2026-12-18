# 复现、构建与恢复

当前源码基准见 [Scene21](scene21.md)。下文保留早期版本的实现、指标和限制，按各节标注的版本解读。

[接手入口](README.md) · [基准](benchmarks.md)

## 先选择复现深度

- 只看历史性能需要本目录的 data、仓库里的分析脚本和 Python 3。不会访问设备。
- 复现主机渲染还需匹配的引擎源码、主题素材、工具及配套数据。准备 Python 3、Pillow、NumPy、Node.js、GCC 和 Bash。示例主机用 Windows 生成资源，WSL 运行检查和 SDK 构建。两个环境进入同一版本的仓库，检查路径与换行。旧网页生成若调用 sharp，需相应 Node 依赖。
- 实机编译另需独立 SDK 环境、目标工具链和板级配置。现场使用的私有协议实现不随仓库分发。公开版需确认离线模块行为。历史工程根目录与实际开发 worktree 可能不同，先核对绝对路径。

## 离线操作

从仓库根目录执行。第一组不需要板卡。

```sh
git status -sb
git rev-parse --short HEAD
python doc/skills/bk7258-performance/scripts/tap_report.py doc/performance/starry-night/data/scene2.txt
bash code/tests/check.sh
```

主机输出位于 `build/themes/001-starry-night/`。已存在配套资源时，优先只执行末尾两项检查。需要重建时在隔离副本保存原始输出后按顺序进行。

```sh
python code/tools/theme_compiler/pack.py
python code/tools/theme_compiler/smooth/compile_sky.py
python code/tools/theme_compiler/smooth/compile_planes.py
python code/tests/sky_decode.py
python code/tools/theme_compiler/smooth/check_rim.py
```

1. 基础包工具生成停车底图、四档母版与 TAP1。若改了原画或量化算法，按 `code/tools/theme_compiler/README.md` 增补主机 LVGL 检查与 verify.py。基础包的误差检查与最终组合图的逐像素检查回答不同问题。
2. compile_sky 生成干净天空修补表、精灵、布局与摘要。compile_planes 从现有原画重建风场和刻度遮罩，按公共绘制规则输出外圈颜色与统一绘制表。旧版 rim.h 是主机生成与对照的一部分，勿因设备运行时不再直接调用而删除。
3. sky_decode 调用 check_scene.py。Scene2 通过全图 196 个新键、196 个复用键和 196 个插值参考，共 588 次。参考与被测代码共享部分精灵绘制算法，能捕获排布和复用错误，无法独立证明共享算法本身的美术质量。
4. check_rim 对比外圈前后，80 帧下 y<130 且半径 148～166 的 3,289 个可动位置有 3,278 个变化，外圈全部 16,357 个位置有 16,317 个变化。分母剔除保护区。这是主机同源对照，不能代替屏幕录像。
5. check.sh 还检查静止图、笔触、单位、尖塔、档位滞回、IMU 覆盖和采样。历史 simulate.py 的双栏月亮对照还需 detail-1.tap 至 detail-4.tap，不属于最终板端运行依赖。

## 编译两个版本

在已设置 BK7258_SDK_ROOT 的 WSL 中执行。输出文件使用不同名称。若需要设备联调，另由本地环境显式提供 BK7258_PROTOCOL_DIR。不要把本机绝对路径或私有文件写入公开示例。

```sh
export BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1
export BK7258_PSRAM_MIB=16 BK7258_DUAL_PLAYER=1
BK7258_THEME_BENCH=1 BK7258_FIRMWARE_OUTPUT="$PWD/firmware/scene-test.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
BK7258_THEME_BENCH=0 BK7258_FIRMWARE_OUTPUT="$PWD/firmware/scene-release.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

目标板项目、主题、内存不匹配时不绕过构建检查。普通双核配置关闭 tap 命令，区别于完全关闭 BK7258_DUAL_PLAYER。检查 SDK 注入的宏、布局头、资源摘要、AP 原始镜像和导出应用。历史补丁 prepare.py 与当前原生入口不可叠加。

## 本次资产清单

地址只描述本机已核对的布局。同一数字地址在片内与外置芯片含义不同。普通应用文件不含下列三份独立动画数据，也不能代替主题 U2 基础图包。

| 位置或产物 | 字节数或状态 | SHA-256 |
|---|---|---|
| U2 0x800000 animation.bin | 6,955,944 | `c5367878522741f08f3c2c78ede00e8dde85db025c39fa5e955fd6126a3dbbe0` |
| 片内 0x420000 smooth.bin | 1,839,568 | `986e9429dd940a36d6d0b2d5d4279494a5b15e106002c0edb2e7aa90d4a2cf71` |
| 片内 0x5e2000 planes.bin | 539,976 | `ccb468205269dd1cd108887e3bcb71e0c36b8881a977e07ecee9b511311d66ff` |
| scene2.bin | 本次测速应用 | `1308b0357348cdf6dee273d845a245f2a225d2f3b90c72a88717e660014e28a0` |
| scene-release.bin | 本次仅编译 | `664e731d8ce78f0ce56b2c072dc3d16396454e77893f1e39c4fe37984edcfbe3` |

应用摘要用于识别当时导出文件。私有模块、工具链、构建时间与公开配置不同都可能导致重编译摘要不同。资源内容变化时，先检查生成参数、尺寸、坐标和受影响引用，再同步修改配对检查，不能跳过校验。

## 上板与回退

1. 仅在有写入授权时识别具体板和端口。记录原应用、已安装资源、板型、分区表、擦除粒度和可恢复来源。不能把另一台板同地址视作空白。
2. 本次曾回读片内 0x600000 附近，发现有数据，未将该区视为空闲。随后核对目标 0x5e2000 起 0xa0000 字节与旧 tap-detail.bin 相同偏移片段，保存副本后才在旧暂存区域更新 planes.bin。新动作未重写 U2 基础动画。其他板必须重新核对。
3. 首先保证应用和数据能成套恢复。核对写入文件摘要及对齐后的擦除终点。出现异常时停止继续覆盖。回退时用原始程序及它所匹配的资源，不能只凭文件名相近混用。
4. 重启看 KF_NOR rc=0、FIRST_HOME_FRAME、DETAIL_READY smooth=1、RIM_READY planes=2069、DUAL_WORKER cpu=2、TAP_READY、TAP_CHECK mismatch=0。首帧对照只覆盖那一次输入。启动后分别走普通、临界波动、两倍速、恢复、双向翻页、IMU 和返回首页。
5. 具体采集顺序见[测试手册](../../skills/bk7258-performance/references/bench.md)。测试期间用户操作或串口丢包导致窗口不完整，就单独标注并重测。收尾还原原始演示状态，保留必要日志，检查公开输出不含协议、设备标识和敏感信息。
