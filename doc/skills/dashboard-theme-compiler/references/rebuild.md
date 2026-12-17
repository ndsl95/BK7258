# 生成依赖和回归

从仓库根目录运行。先检查工具依赖和现有产物，使用同一份源码、底图、主机编译器和颜色处理环境。Node.js 负责笔触场，GCC 编译共享的 C 算法，Python 使用 NumPy 和 Pillow。

| 改动 | 首先追踪 | 回归重点 |
|---|---|---|
| 原画裁剪、坐标、色表 | doc/round66/assets/1、pack_round66.py、bake.py、pack.py | 停车图、月亮中心、刻度对齐、主包与叠加资源一起再验 |
| 天空流线、建筑 | doc/starry-five/flow.cjs、主题 motion.c、generated/flow.inc | 修改源并重新生成，测循环、地平线、树冠、教堂尖塔、门窗 |
| 月亮、星星 | smooth/sample.c、compile_sky.py、sprite_renderer.h | 黑白底推导透明度，校验精灵边框和干净天空，检查缩小时旧轮廓 |
| 刻度及外圈 | doc/starry-20261217/art.cjs、smooth/rim.py、compile_planes.py | 同步几何、外圈运动、受保护像素、表的覆盖与相位回绕 |
| 图块或缓存布局 | quantize.c、pack.py、sdk_headers.py、主题 manifest.h | 索引排序、步长、偏移、CRC、固件容量、回退与地址归属 |
| 仅修改前景字体排版 | readings.h、dial.h 和相关字体来源 | 先确认字形是否烘进背景。若无，避免无关整包重写 |

## 星月夜回归命令

已有配套 animation.bin 与 background.bin 时从第二行开始。首行只在确需重建基础包的隔离副本执行。重做基础包后按工具 README 另跑主机 LVGL 与 verify.py。

```sh
python code/tools/theme_compiler/pack.py
python code/tools/theme_compiler/smooth/compile_sky.py
python code/tools/theme_compiler/smooth/compile_planes.py
python code/tests/sky_decode.py
python code/tools/theme_compiler/smooth/check_rim.py
bash code/tests/check.sh
```

- 编译时发现摘要不匹配，先排查版本和量化差异。旧 TAP1 被多个工具按摘要绑定，不能删除断言来让新旧资产混用。生成头也要配套，检查偏移、记录数和真实 payload。
- 统一绘制表需要逐像素验证所有权。以空计数图开始，为每条记录的实际覆盖像素加一。期望动态区域和精灵恢复区各为一，永久静态区为零。部分 2×2 图块必须按位选择。记录使用小端偏移，检查末端、跨行和长度上限。
- 对新键、相同键、相同键加邻帧三种情况分别检查。对照组使用标量渲染器和独立的颜色运算，检查整张 360×360 图。插值测试允许设计中的改变，其余位置要求逐值相等。检查存在旧精灵的区域不会被直接复制。
- 做动图时从无损中间帧生成，标实际速度与裁剪范围。量化后的 GIF 或 WebP 仅供观看。数值验证使用编码前数组，避免将压缩噪声当成运动。
