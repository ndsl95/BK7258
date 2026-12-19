# 原生主题开发和预渲染工具

**入口**　[Agent 操作指南](AGENT.md) · [三套原生参考](../../../themes/README.md) · [原生工坊](theme.html) · [已登记原生主题的 WiFi 切换](../../../doc/theme-wifi/native.md)

打开 theme.html 可以查阅 108 套参考图。使用 python3 -B code/tools/theme_compiler/workshop.py 生成 build/native/index.html，包含当前仓库的 Skills 正文。图片从本地仓库读取，更新 Git 工作区后重建即可。更改参考清单时加 --index 同步 references.js。工坊只浏览原画、工程和开发文档。新主题用 agent.py init、preview、build。

## 底层动画资源

**完整复现星月夜**　运行 `python -B code/tools/theme_compiler/compile_theme.py 1 --scene21`。需要 Python 3.10+、NumPy、Pillow、GCC 和 Node.js。此模式只接受默认的 001 原画和帧数，校验三份资源和 1040 帧像素。默认输出 build/themes/001-starry-night，目录须为空。使用 `--output` 隔离生成时，给后续构建设置同一目录的绝对路径 `BK7258_SCENE_DIR`。详见 [完整实测与构建](../../../doc/performance/starry-night/scene21.md)。

下列基础命令适合其他主题及母版导入。编译前按实际动态图块数估算 TAP1 字节数，超出 --limit 会在量化前停止。theme.json 记录母版及成品摘要、预算余量和量化误差。预算只覆盖基础动画包。运行 `python code/tests/theme_compiler.py` 验证导入、透明区间、预算边界和拒绝覆盖。

在仓库根目录运行，需小端主机、Python、NumPy、Pillow 和 GCC。

```sh
python code/tools/theme_compiler/compile_theme.py 1
python code/tools/theme_compiler/compile_theme.py 32
python code/tools/theme_compiler/compile_theme.py 43 --master path/to/master.rgb565 --counts 40 44 48 64 --output build/themes/043-trial --limit 8388608
```

- 001 星月夜和 032 富春山居图可直接从各自的原图和现有运动函数生成背景。其他目录已登记的主题可导入 RGB565 动画母版。主题编号决定布局。母版为无头的 360×360 小端 RGB565，第一帧停车，其余按 25%、50%、75%、100% 强度依次排列，每档 1～256 帧。应使用干净底图，避免烘入实时数据和告警。Unity 可导出无损逐帧画面，在电脑上统一上下方向、合成透明层后转换成上述母版。ASTC、ETC1、ETC2 压缩字节不能直接作为 `--master` 输入。
- 默认写入 build/themes/编号-tap，要求输出目录为空。更换 --output 可以保留不同实验结果。自动找出发生变化的 2×2 图块，生成每块 16 色的时间调色板、逐帧索引、按行连续区间 runs.json 与布局 layout.json。theme.json 包含摘要、按 101 个槽估算的基础缓存空间和量化统计。该估算不含精灵、帧缓冲及引擎开销。Scene21 扩容后使用 77 + 40 个槽，单独按 `header_and_palette + 117 * frame_bytes` 核算，当前为 4,472,184 字节。
- 使用现有 theme_engine/animation_player.c 测试坏包、静态像素、停车帧、每一档及循环边界，成功后输出 animation.bin。--limit 是包体上限。max_quantized_pixels 统计单帧可能发生量化差异的位置数，不能当成全帧无损。
- 这是主机端基础背景编译器。星月夜的精灵、外圈与三缓冲路径另有配套数据。其他主题要上板仍需对应的设备描述和空间分配。不要用新包覆盖已经配套的资源，不会自动烧录。

---

# 星月夜背景预渲染

[主题 001 的双核构建与板测](smooth/README.md)使用连续缩放和渐进加载。下文说明基础 TAP1 包。

主机依赖 Python 3、NumPy、Pillow 和 GCC。以下命令在仓库根目录执行。第二步使用已配置 BK7258_SDK_ROOT 的 Linux / WSL 和原有 LVGL 主机测试环境。若跨 Windows 和 WSL 执行，每步先切到同一仓库根目录。

1. 运行 `python code/tools/theme_compiler/pack.py`。程序调用主题 001 的 motion.c，使用打包器相同的 RGB565 底图及月亮中心，生成母版与播放包。
2. 在 Bash 执行以下命令，生成带仪表的原始帧。

```bash
out="$PWD/build/themes/001-starry-night"
ROUND_HOST_ID=1 STARRY_ANIMATION="$out/animation.bin" \
 STARRY_RGB565="$out/dashboard.raw" STARRY_SWEEP="$out/sweep.raw" \
 bash doc/round66/host.sh --check
```

3. 运行 `python code/tools/theme_compiler/verify.py`，使用 C 解码器验证所有帧、静止像素、回绕和损坏数据。输出目录为 `build/themes/001-starry-night`。preview.webp 是 75 km/h 的循环，sweep.webp 是 10 秒车速往返，comparison.png 左侧为误差最大帧的母版，右侧为解码结果。quality.json 只衡量采样点压缩误差，不衡量强度分档或时间采样误差。

## 资源约定

- theme.json 描述资源和 SHA-256，layout.json 导出原布局，background.bin 为未叠加动效的底图，播放仅依赖 animation.bin。原仪表布局仍由打包的 r_meta 驱动。
- TAP1 小端头为 `<4sHHII4H`，依次为魔数、宽高、活动块数、正文 CRC32、四档帧数。正文包含停车 RGB565 全帧、递增的 2×2 块编号表（uint16）、每块 16 色 RGB565 色表和按帧排列的索引。每块每帧两个字节，每行一个字节，左像素在低四位。可随机跳帧。
- 速度为零或缺失时使用停车帧。运动时按速度与满幅阈值之比选取 25%、50%、75%、100% 四档，切换点为 37.5%、62.5%、87.5%。相位仍由原始连续速度公式推进。跨档月亮大小、位移幅度可见阶跃。
- 播放器位于 `code/projects/wb5e_lvgl/ap/theme_engine`。在 UI 线程用 theme_mount 挂载对齐且常驻的可信数据，释放前先传 NULL 卸载。生产固件暂未分配 U2 区域或自动加载，未挂载时继续使用原绘制流程。上板前须检查 Flash 分区、PSRAM 连续余量、启动时间与帧率，不能直接把 animation.bin 当作固件烧录。

## 可选的透明精灵行范围

在基础命令中增加 `--sprites manifest.json`，输出目录中会生成 sprite_spans.inc。对应的索引纹理文件需单独保留。字段 file 相对清单所在目录，offsets 按字节指向各精灵调色板起点，sizes 为奇数边长，frames 为每个精灵的帧数。每个调色板有 1024 字节，后接从左上角起按行排列的单字节索引，索引 0 必须透明。示例使用当前 001 的 smooth.bin。

~~~json
{"file":"smooth.bin","offsets":[937628,1491192,1640044,1730496,1792916],"sizes":[87,45,35,29,25],"frames":73}
~~~

编译器同时检查相邻两行，并向左包含一个采样点，保证双线性采样能读到透明边缘。每条 16 位记录低字节为首列，高字节为结束列（不含）。运行时按实际缩放值生成一次精确的坐标和权重表，横纵轴复用。星月夜 SDK 构建从校验过的素材直接调用同一生成器。通用入口只生成范围表，不会替换动画包或更改设备分区。
