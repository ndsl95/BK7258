# 富春山居图与凯风快晴 · 五页版

[下载 32 富春山居图](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip) · [下载 40 凯风快晴](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip) · [返回首页](../../README.md) · [版本与下载](../releases/README.md) · [烧录说明](../releases/flashing.md#富春与凯风五页版) · [富春操作图](32/navigation.png) · [凯风操作图](40/navigation.png)

两套主题保留作者手调的构图，各自独立编译。仅用于 PCB1_2、ST77916 360 × 360、16 MiB PSRAM 和 8 MiB U2。下图由 LVGL 主机运行固件绘制代码生成，读数为模拟数据。**五页版尚未上板或实车验证。**

| 主题 | 主仪表 | 纯背景 | 驻车状态 |
| :--- | :---: | :---: | :---: |
| 32 富春山居图 | ![竹叶刻度和行车读数](32/32.png) | ![远山薄雾、芦苇和舟下波纹](32/32-bg.png) | ![山水与姿态](32/attitude.png) |
| 40 凯风快晴 | ![火山升温、喷发和回落](40/40.png) | ![云带、熔岩和山脚光影](40/40-bg.png) | ![富士山与姿态](40/attitude.png) |

首页动图每轮 4 秒，模拟车速在 0–160 km/h 间变化。凯风用加速回放展示山体蓄热与回落，播放帧率不代表实板速度。纯背景保留固定构图，去掉读数、刻度和指示灯。

| 主题 | 启动与资源加载 | 画面与设备 |
| :--- | :---: | :--- |
| 富春 | ![飞鸟与加载进度](32/startup.png) | [页面总览](32/overview.png) · [四行列表](32/lists.png) · [异常与确认](32/more.png) · [校验](../../releases/Fuchun/20261218-five/SHA256SUMS) |
| 凯风 | ![日出与加载进度](40/startup.png) | [页面总览](40/overview.png) · [四行列表](40/lists.png) · [异常与确认](40/more.png) · [校验](../../releases/Kaifeng/20261218-five/SHA256SUMS) |

## 滚轮与触摸

**主仪表 ↔ 电芯详情 ↔ 车辆状态 ↔ 驻车状态 ↔ 设置菜单**。转动滚轮或左右滑动循环翻页。按住 0.7 秒再松开回首页，放弃未保存的调整。

| 一级页 | 操作 |
| --- | --- |
| 主仪表 | 短按直达设置选择。点左下图标进控制器，右下进保护板，返回原入口 |
| 电芯详情 | 最多 32 串同屏，显示压差、高低值。有数据时不再展开单串，无数据时短按进入保护板连接 |
| 车辆状态 | 短按查看故障，再短按返回 |
| 驻车状态 | 短按进入校准，默认取消。车辆静止且采样稳定时，选中确认归零后短按 |
| 设置菜单 | 翻到此页后短按开始选择，转动定位，短按进入。选退出选择后继续翻页 |

显示设置可切换电压或电量，调整屏幕亮度和主题动效。富春的「江风满幅车速」控制雾气、水纹与芦苇的最大变化。凯风的「喷发速度」控制开始蓄热喷发的车速，降至设定值以下 4 km/h 时开始回落。两项均默认 75 km/h，可在 30–140 km/h 间每格调整 5 km/h。短按保存，点取消放弃。车速读数和竹叶量程独立于设置。

设备管理 → 保护板或控制器 → 搜索 → 选择 → 确认。每页最多 4 台，下拉下一页、上滑上一页，滚轮可跨页。绑定和解绑须明确确认。系统信息显示本机主题和硬件。

## 构建与复现

按[编译说明](../releases/flashing.md)准备环境。公开源码默认构建离线演示，发布包包含设备连接模块。每次只选一个编号。以下命令在仓库根目录执行，不会写入设备。

```bash
export BK7258_THEME=kaifeng_nor BK7258_PSRAM_MIB=16
export BK7258_ROUND_ID=32  # 凯风快晴选择 40
id=$BK7258_ROUND_ID
out=firmware/landscape-five/$id
mkdir -p "$out" "firmware/round66/$id"
for p in bk7258_bms_nor_install wb5e_lvgl_pcb1_2_bms_nor; do
  BK7258_FIRMWARE_OUTPUT="$PWD/$out/$p.bin" bash code/scripts/build.sh "$p"
done
cp "firmware/round66/$id/u2.bin" "$out/"
export ROUND_HOST_ID=$id ROUND_FRAME_DIR="$PWD/$out" ROUND_APNG_DIR="doc/landscape-five/$id"
bash doc/round66/host.sh
bash doc/round66-motion/render.sh "$id"
node doc/round66-motion/export.cjs "$id"
node doc/starry-20261217/motion.cjs "$ROUND_APNG_DIR"
```

两套都完成后运行 `node doc/landscape-five/map.cjs` 生成箭头图，再运行 `python3 -B doc/landscape-five/package.py` 校验与打包。清单输出在各自的本地目录。仅当底图或字形改变时才需重新运行 `node doc/landscape-five/assets.cjs` 和 `node doc/starry-five/firmware/glyphs.cjs`。工具需要 Node.js、sharp、Playwright、Edge、Python 3 和 Pillow。

主机测试覆盖安装中断恢复、错包拒绝、CRC、加载进度、五页循环、滑动、短按、长按、四行列表、确认与取消、故障和姿态校准。实板触摸、蓝牙配对、亮度与设置断电保存、实际刷新速度和行车可读性仍待验证。旧版记录见[富春六页](../bk7258-fuchun-20261214/RELEASE.md)与[凯风八页](../bk7258-kaifeng-20261214/RELEASE.md)。
