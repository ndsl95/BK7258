# 星月夜双核播放

适用于 16 MiB PSRAM 的 PCB1_2、主题 001。其他主题和默认构建不启用这条路径。预渲染使用 Python、Pillow、NumPy、GCC 和 Node.js。先按[基础包说明](../README.md)准备 animation.bin 和 background.bin，再从仓库根目录运行以下命令。

```sh
python code/tools/theme_compiler/smooth/compile_sky.py
python code/tools/theme_compiler/smooth/compile_planes.py
python code/tests/sky_decode.py
python code/tools/theme_compiler/smooth/check_rim.py
bash code/tests/check.sh
```

compile_planes.py 按原画的 81 根刻度、圆弧和字框裁剪风场，生成 16 个相位及统一绘制表。它检查每个需要恢复的像素恰好有一个来源。sky_decode.py 比较 196 张原始背景及对应的复用帧、插值帧。check_rim.py 只需本轮生成的资源。旧版独立精灵实验包不参与构建。

## 构建与资源

在已配置 SDK 的 WSL 中直接构建。需要测速时额外设置 BK7258_THEME_BENCH=1，默认关闭 tap 命令。SDK 头文件由 sdk_headers.py 校验并生成。

```sh
BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 \
BK7258_DUAL_PLAYER=1 bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

本测试板已有 U2 的 animation.bin（0x800000）和片内暂存区的 smooth.bin（0x420000）。新文件 build/themes/001-starry-night/smooth/planes.bin 占用片内 0x5e2000 起 539,976 字节，属于之前测试包的已核对旧数据区域。三份资源均独立于应用包。其他主板需要重新核实布局。读取时校验 CRC，启动日志应出现 DETAIL_READY smooth=1、RIM_READY planes=2069、DUAL_WORKER cpu=2 和 TAP_CHECK mismatch=0。

## 帧与数据所有权

- 外置 TAP1 常驻帧和动态缓存由 prefetch 管理，内部资源并行读取。渲染期间当前帧和预测帧都禁止淘汰。TAP_READY 表示开始播放，预读仍在后台进行。
- scene.h 将静态恢复区、普通图块、涉及刻度的部分图块及外圈合成到同一张纯背景。静态区域只初始化一次。重复底图时只从上一张纯背景复用无精灵的完整图块。若下一张已缓存，上部天空的这些图块可混合向下一帧。月亮、星星由 sprite_renderer 独立缩放。
- CPU2 写入后台缓冲，完成后发布。CPU1 用 DMA2D 将已完成的背景复制到显示缓冲，再叠加实时指针、读数和告警，首帧提交后提前复制同一背景。CPU2 未完成时继续显示最近的背景。切页时等待传输完成，并丢弃过时的队列。
- 首页 ap_cmd tap 2 测正常刷新，ap_cmd tap 3 测临界速度波动。sent 是已完成发屏数，bg 是背景交接数，unique 是源帧变化，reused 是重复底图，blended 是启用局部插值的重复帧。后两项有重叠。late 是前景取用时尚未准备好的次数。dma 仅包含取用时的同步复制开销，不含异步复制期间。测试时保持首页。


## 实机元素计时和对照实验

在仓库根目录运行。建议先运行 code/tests/sky_decode.py 检查三缓冲、连续缩放和半帧插值。板测需要未绑定设备、测速固件、首页、pyserial 和新的日志文件名。串口示例按实际设备替换。

~~~sh
python code/tests/ride_bench.py trip.log --port COM21 --parts
python code/tests/ride_bench.py trial.log --port COM21 --modes 2 --masks 47 43 47 --parts
python code/tests/ride_bench.py trip.log --parts
~~~

每组预热约 1 秒，再测约 10 秒。模式 1 城市，2 高速，0 恢复本机演示。结束时关闭模拟并恢复帧率和实验选项。基准值 47，位权相加。1 表示缩放查表和精灵有效区间，2 表示外圈片内底图，4 表示保留同一缓冲区上次原始编码用于差分，8 表示跳过相同像素对的混色，16 表示提前截止 DMA 排队等待，32 表示文字坐标表，64 表示使用 CPU0 的 120 毫秒车速预测提示预读。测速开关不控制数字缓存及代码段放置。切换开关仅用于实验。

PART_BG 按被接纳的背景帧平均，单位微秒。先按不重叠绘制区间分组，sky、mid、low 以首行 215、270 为界，rim 为外圈，restore 为精灵下的静态底色恢复及收尾。star1 至 star4 按 sprites.def 顺序。PART_FG 按前景帧平均，acquire 和 join 是等待点的墙钟耗时，queue 包含排队开销，三者均不能代表完整 DMA 总线耗时。arc 是已走过的刻度和弧线，needle 是指针，lights 是灯光判断和实际亮起时的绘制。输出包含熄灯帧，短步骤的单帧精度受 RTC 分辨率影响。前后景并行，禁止相加推算 FPS。

后台只对本缓冲区上次没有插值和复用的完整帧保留编码引用。发布任务前在显示锁内固定新旧槽，接纳后再释放旧历史槽，精灵覆盖区禁止跳过。修改资源布局时重新验证不重叠、槽数、内存余量和四档跨界。

### Scene20 天空分项

开关 128 复用精灵下方的干净像素并启用专用命中循环，默认测试值从 47 更新为 175。Scene21 中 45 为正常背景上限，关闭天空时自动改用 60，实际目标以 SKY_PREF 的 hz 与 CADENCE 为准。256 临时强制静态天空，适合不写用户偏好的对照。使用 `--masks 47 175 431 --modes 1 2` 时先确认菜单中的天空笔触已开启。静态模式在每个缓冲区首次进入时恢复上方 216 行，以后只从干净驻车帧恢复精灵范围。不得跨切换复用插值和差分历史。

SKY_TIME 的 fresh、copy、blend、hit、parked 是五种互斥路径的天空总耗时，单位微秒，n 按同一顺序给出帧数。各路径均含像素写回，不能把它们相加。clean 是完整且不含精灵的天空区间平均耗时，包含在 PART_BG 的 sky 中。parked 模式计入恢复精灵矩形的时间。生成新素材后运行 `python code/tests/sky_decode.py` 验证静态天空、切换和三缓冲的一致性。
