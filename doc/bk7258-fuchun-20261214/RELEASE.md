# 富春山居图 · 竹叶版

> 本页保留旧版实板记录。新版已改用[五页导航与独立资源](../landscape-five/README.md)，请按[新版烧录步骤](../releases/flashing.md#富春与凯风五页版)操作。

2026-12-14 定版，适用于搭载 ST77916 360 × 360 圆屏的 BK7258 PCB1_2。保留本主题的山水底图、书法数字、资源生成脚本和编译输入。完整固件及本机测试记录另行离线归档。

## 六页预览

作者手动调整的竹叶版。首页 GIF 由 LVGL 在主机上渲染，分辨率为 360 × 360，每秒 25 帧，10 秒循环。六页均使用模拟数据，在线状态展示归档完整版的界面。公开版不提供蓝牙连接。

| 01<br>行车仪表 | 02<br>电池保护板 | 03<br>保护板连接 |
| :---: | :---: | :---: |
| ![车速与竹叶刻度联动](../showcase/animations/fuchun.gif) | ![各节电芯电压及压差](../showcase/pages/02.png) | ![ANT 保护板连接状态](../showcase/pages/03.png) |
| 竹叶随车速逐片点亮 | 查看单体电压与压差 | 查看 ANT 绑定状态 |
| **04<br>控制器连接** | **05<br>温度与故障** | **06<br>显示设置** |
| ![远驱转速与连接状态](../showcase/pages/04.png) | ![温度与故障状态](../showcase/pages/05.png) | ![电压和剩余电量选项](../showcase/pages/06.png) |
| 查看远驱转速与状态 | 短按进入[驻车姿态](../showcase/pages/tilt.png) | 切换首页电压或电量 |

[首页静帧](../showcase/pages/01.png) · [调整前后对比](../showcase/README.md#富春山居图调整前后) · [滚轮操作](../showcase/guide.md)

### 连接状态

![左起为在线、重连和离线的 LVGL 模拟画面](link.png)

## 构建

当前公开源码默认生成离线演示版。下文的设备绑定、重连、图标状态和实板校验记录对应原归档完整版。公开版不包含两台设备的通信实现，无法通过搜索按钮连接设备。

在已配置的 Beken SDK 和 WSL 环境中从仓库根目录运行。默认 SDK 目录为 /root/bk7258，可通过 BK7258_SDK_ROOT 指定。已验证环境的 SDK 基线为 bdbce61eee63ee122da54dc97cb975fc49f01ee1。

```bash
BK7258_THEME=fuchun BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_fuchun.bin" bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

[主题实现](../../code/projects/wb5e_lvgl/ap/fuchun.c)和[仪表首页](../../code/projects/wb5e_lvgl/ap/hyperx_speedometer.c)使用本目录的 fuchun_assets.inc。正常编译无需重新生成。要调整美术时，在具有 Edge、微软雅黑、宋体、Playwright 和 sharp 的 Windows 环境中运行 `node pack.cjs`，以 landscape.png 和 digits.png 重建资源。

本版依赖 U2 外部 NOR 地址 0x690000 上已经安装的共用字库，载荷 CRC32 为 5a1099b5。山水和竹叶位于应用内。仪表使用 SC7A20 三轴加速度计和 U10 EEPROM。底部左侧为 FarDriver，右侧为 ANT BMS。绿勾表示在线，红点表示连接中或等待重试，红叉表示未绑定或失败。未绑定的设备不会自动连接。两台均未绑定时首页自动演示，读数为模拟值。

## 操作与校验

- 转动滚轮切换六页。第 5 页短按进入驻车姿态，静置后长按归零，短按返回。仅提供相对静态角度参考。
- 第 6 页短按开始选择，转动切换电压和 SOC，短按保存，长按取消。U10 分别保存显示偏好和两台设备的绑定信息。
- 定版 AP 在实板回读的 1,585,152 字节与刷写文件完全一致。实板检查覆盖未绑定启动、滚轮页面切换、姿态归零和设置取消。蓝牙在线、重连和图标点击使用主机模拟测试，尚未完成实车验证。
- 离线保存的原整包 SHA-256 为 `32ef8d6fbfe29781db6df267044b96758fadf9b6b457c62755cb2f5b5bbfecc1`。重新编译会写入不同的时间戳及校验字节。
