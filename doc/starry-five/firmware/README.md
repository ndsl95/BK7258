# 01 星月夜 · 五页固件试用版

[下载独立固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-five-pcb1-2-20261217/BK7258-PCB1_2-001-StarryNight-5.zip) · [安装步骤](../../releases/flashing.md#星月夜五页版) · [五页层级图](../overview.png) · [连接流程](../connections.png) · [下载交互设计稿](../index.html?raw=true) · [实际绘制帧](overview.png) · [异常和确认状态](more.png) · [启动动画](startup.png) · [首页动图](1.png) · [驻车动图](attitude.png)

仅用于 PCB1_2、ST77916 360 × 360、16 MiB PSRAM 和 8 MiB U2。一个固件只包含星月夜。五页预发布包已编入设备连接模块，公开源码默认使用离线接口。尚未上板或实车验证。

## 怎样操作

![按一级、二级、三级排列的 LVGL 模拟画面](overview.png)

正转向右，反转向左，首尾循环。屏幕左滑等同正转，右滑等同反转。**在任意页按住滚轮或屏幕满 0.7 秒再松开，放弃未保存调整并回首页。**

| 一级页 | 短按 | 后续操作 |
| --- | --- | --- |
| 01 主仪表 | 直达设置选择 | 点左下控制器或右下保护板图标直达连接页，返回时回主仪表 |
| 02 电芯详情 | 有数据时留在总览，无数据时进入保护板连接 | 最多 32 串同屏，标出最低与最高值。取消单串详情 |
| 03 车辆状态 | 查看故障详情 | 再短按回车辆状态 |
| 04 驻车状态 | 打开姿态校准，默认取消 | 车辆静置后转一格选确认归零，再短按。检测到行驶、采样无效或不稳定时无法确认 |
| 05 设置菜单 | 开始选择 | 转动定位，短按进入。选「退出选择」恢复一级翻页 |

| 二级菜单 | 三级或操作 |
| --- | --- |
| 显示设置 | 首页读数选电压或剩余电量。亮度每格 5%，范围 10–100%，默认 85%。日轮满幅车速每格 5 km/h，范围 30–140，默认 75，只影响画面。短按保存，点取消放弃调整 |
| 设备管理 | 保护板连接、控制器连接。搜索、翻页、绑定、解绑、重试在连接页内完成。绑定和解绑先选中确认项再短按 |
| 系统信息 | 只读，短按返回 |

## 镜像与验证

[校验清单](../../../releases/StarryNight/20261217-five/SHA256SUMS)包含 ZIP、安装器和运行镜像。构建输出位于 `firmware/starry-five/BK7258-PCB1_2-001-StarryNight-5.zip`。按包内 README 和 SHA256SUMS 操作，先备份主控与 U2。复用星月夜八页日轮版安装器，U2 资源逐字节相同，载荷 CRC32 为 `501eb7a2`。核实设备已有相同资源后可只更新运行镜像。新中文字符随运行固件存放。旧六页版安装脚本不适用。

- SDK 独立编译运行镜像，检查分区上限、安装器、主题头、分段 CRC、图标和新菜单文本。保留内部屏幕 ID，一级页对应 `dash_page` 的 1、2、5、7、6。
- LVGL 主机测试覆盖双向循环、焦点、返回、长按分支、触摸坐标、保存与取消、设备操作、故障与校准保护。输入从事件分发层注入。43～108 号原主机测试另行通过。
- U10 模拟测试验证重新载入、越界拒绝、坏记录回退与已有数据保护。亮度保存在 0x55 的 0x40 / 0x50，无法写入时只在本次生效。
- 实板待测项目包括滚轮和触摸时序、P24 背光 PWM 亮度和取消恢复、断电重启、真机蓝牙配对、行驶保护及静置归零。

## 复现

从仓库根目录按[编译说明](../../releases/flashing.md)准备 SDK。改动中文文案后用带 Playwright 和 Edge 的 Node 环境运行 `node doc/starry-five/firmware/glyphs.cjs`。以下命令还需要 Pillow、C 编译器、Node.js 和 sharp。打包脚本使用 Python 断言，请保留断言。

```bash
export BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16
out=firmware/starry-five
mkdir -p "$out" firmware/round66/1
for p in bk7258_bms_nor_install wb5e_lvgl_pcb1_2_bms_nor; do
  BK7258_FIRMWARE_OUTPUT="$PWD/$out/$p.bin" bash code/scripts/build.sh "$p"
done
cp firmware/round66/1/u2.bin "$out/"
python3 doc/starry-five/firmware/prefs.py
ROUND_HOST_ID=1 bash doc/round66/host.sh
node doc/starry-20261217/motion.cjs doc/starry-five/firmware
ROUND_HOST_ID=1 ROUND_FRAME_DIR="$PWD/$out" bash doc/round66-motion/render.sh 1
ROUND_FRAME_DIR="$out" ROUND_APNG_DIR=doc/starry-five/firmware node doc/round66-motion/export.cjs 1
python3 doc/starry-five/firmware/package.py
```
