# 01 星月夜 · 八页日轮版

[返回首页](../../README.md#星月夜) · [下载独立固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-pcb1-2-20261217/BK7258-PCB1_2-001-StarryNight-20261217.zip) · [安装步骤](../releases/flashing.md#星月夜八页版) · [校验清单](../../releases/StarryNight/20261217/SHA256SUMS) · [九宫格总览](overview.png) · [旧六页版](../bk7258-starry-night-20261212/README.md)

**PCB1_2 · ST77916 360 × 360 · 16 MiB PSRAM · 8 MiB U2**。2026-12-17 预发布版，已独立编译并完成 LVGL 主机模拟。旧六页版有实板记录，本次八页版尚未上板或实车验证。

AI 使用 [round-dashboard-ui](../skills/round-dashboard-ui/SKILL.md) 绘制，按作者通过 Vibe Coding 确认的[日轮动效](../bk7258-starry-sun-20261214/sun.js)实现。画作及来源见[旧版美术说明](../bk7258-starry-night-20261212/README.md)。下图使用固件绘制代码与模拟信号生成，动画速度不代表实板帧率。

| 00 · 启动与资源校验 | 01 · 行车静帧 | 08 · 驻车静帧 |
| :---: | :---: | :---: |
| ![日轮随资源校验进度展开](startup.png) | ![车速 68 km/h](pages/01.png) | ![模拟左倾 12 度、后仰 3 度](pages/08.png) |

启动动画演示按已校验字节推进的进度。首页右上角日轮中心固定，车速从零升到设定值时，日轮半径从 10 增至 35 像素。继续加速时，指针按 0–160 km/h 量程移动，数字继续显示车速。车速缺失时指针隐藏，读数显示双横线。

| 01<br>行车仪表 | 02<br>电池保护板 | 03<br>保护板连接 |
| :---: | :---: | :---: |
| ![星月夜首页，车速上升时日轮和金色刻度同步变化](home.png) | ![星月夜电芯电压与压差](pages/02.png) | ![星月夜保护板连接](pages/03.png) |
| 金色日轮与指针<br>转向、灯光与挡位 | 32 串电芯<br>[短按看单串](pages/state-14.png) | [搜索保护板](pages/state-10.png)<br>绑定与解绑 |
| **04<br>控制器连接** | **05<br>温度与故障** | **06<br>显示设置** |
| ![星月夜控制器连接及车速](pages/04.png) | ![星月夜温度与故障](pages/05.png) | ![星月夜显示设置](pages/06.png) |
| [搜索控制器](pages/state-11.png)<br>车速、电压与挡位 | [故障示例](pages/state-18.png)<br>短按回首页 | 切换电压<br>或剩余电量 |

| 07 · 日轮满幅车速 | 调节中 | 08 · 驻车姿态 |
| :---: | :---: | :---: |
| ![默认满幅车速 75 km/h](pages/07.png) | ![滚轮调至 80 km/h 等待确认](pages/state-27.png) | ![星月夜 IMU 模拟，山脊与地平线随横倾俯仰变化](attitude.png) |
| 30–140 km/h<br>每格 5 km/h | 短按保存<br>长按取消 | 固定金色双翼<br>静置后长按归零 |

## 状态对照

| 近光与左转 | 远光与右转 | 双闪与重连 |
| :---: | :---: | :---: |
| ![两端在线](pages/state-90.png) | ![控制器离线](pages/state-91.png) | ![两端重连](pages/state-92.png) |
| **驻车零速** | **三位车速、负电流与告警** | **无数据** |
| ![零速和 P 挡](pages/state-32.png) | ![138 km/h、100% 电量及负电流](pages/state-95.png) | ![缺失数据和双端离线](pages/state-13.png) |

- 左下闪电进入远驱控制器页，右下蓝牙电池进入蚂蚁保护板页。绿勾为在线，红点为重连，红叉为未连接。[灯灭与保护板离线](pages/state-93.png) · [搜索结果](pages/state-15.png) · [绑定确认](pages/state-16.png) · [解绑确认](pages/state-21.png)
- 首页反向滚动一格查看第 8 页。三轴加速度与相对角度同屏显示。[水平](pages/state-8.png) · [行驶中](pages/state-9.png) · [传感异常](pages/state-38.png) · [手动归零](pages/state-39.png)
- 第 7 页短按进入，滚动修改，短按保存或长按取消。[下限](pages/state-29.png) · [上限](pages/state-28.png) · [模拟保存](pages/state-30.png)

## 单独构建

以下命令对应八页版发布时的源码。当前 01 号构建和主机测试已切到[五页试用版](../starry-five/firmware/README.md)。复现八页版请使用发布时的提交，保留原版校验清单。

沿用外置资源构建入口，固定 `BK7258_ROUND_ID=1`。运行固件只包含星月夜。请先按[编译说明](../releases/flashing.md)配置 WSL 和 SDK。公开源码默认使用离线蓝牙接口。发布包编入设备连接模块，私有协议实现不随源码提供。与旧六页版的 `BK7258_THEME=starry` 构建和安装脚本分开使用。

```bash
export BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16
for p in bk7258_bms_nor_install wb5e_lvgl_pcb1_2_bms_nor; do
  BK7258_FIRMWARE_OUTPUT="$PWD/firmware/round66/1/$p.bin" bash code/scripts/build.sh "$p"
done
ROUND_HOST_ID=1 bash doc/round66/host.sh
ROUND_HOST_ID=1 bash doc/round66-motion/render.sh 1
ROUND_APNG_DIR=doc/starry-20261217 node doc/round66-motion/export.cjs 1
mv doc/starry-20261217/1.png doc/starry-20261217/home.png
node doc/starry-20261217/motion.cjs
```

仓库已保留[本主题资源](../round66/assets/1/)。重绘资源时在编译前运行 `node doc/starry-20261217/art.cjs`。导出依赖 Pillow、Node.js 与 sharp。维护者可用 `package.py` 验证和打包，运行会重写本版校验清单。
