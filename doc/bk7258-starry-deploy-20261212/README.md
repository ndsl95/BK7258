# BK7258 PCB1_2 星月夜

适用于这块已装共用字库的 PCB1_2 仪表。主题包内有两份相互配套的固件，设备只运行星月夜。切换主题时也要一起更新图像和程序。原版程序单独刷回后无法读取新图片。

## 刷写

解压整个包，在已装 BKFIL 的电脑上使用 PowerShell 7。默认加载器位于 H:\BK7258\tools\BKFIL\windows\bk_loader\bk_loader.dist\bk_loader.exe，可用 -Loader 指定位置。关闭占用串口的工具并保持供电。

```powershell
./install.ps1 -Port COM14
```

脚本先核对两份固件的 SHA-256 和设备响应，再执行以下步骤。

1. 烧录 all-app_starry_install.bin。安装器检查包头，比较每个扇区，仅替换两处图片，逐扇区回读。收到 STARRY_VERIFY PASS 后才写下一份固件。
2. 烧录 all-app_starry_app.bin。启动后自动重启检查三个资源校验值，串口模拟波轮双向遍历六页，结束时停在首页。

安装器运行期间没有仪表界面。若中途断电且未通过串口检查，先检查设备和串口。确认设备后可用 BKFIL 手动重烧安装器，等待 STARRY_VERIFY PASS，再刷运行固件。两次均用 921600 波特、起始地址 0、关闭全片擦除、写后重启。运行日志用 115200 波特。

## 资源

| 内容 | 位置 | 数据校验 CRC32 |
| --- | --- | --- |
| 首页底板、光带及数字 | U2 0x600000 | 888c0895 |
| 共用字形，沿用已装内容 | U2 0x690000 | 5a1099b5 |
| 电芯页底板 | U2 0x700000 | 7d3e28ef |
| 第 3 至 6 页共用背景 | AP 程序内一份 | 499f00a3 |

安装器仅对 0x600000–0x684FFF 和 0x700000–0x71FFFF 内的图片扇区开放擦除，末扇区保留非图片尾部数据。采用 [Winbond W25Q64JV 数据手册](https://media.digikey.com/pdf/Data%20Sheets/Winbond%20PDFs/W25Q64JV_RevK_3-10-21.pdf) 的 4 KiB 扇区操作。蓝牙绑定存储和显示偏好不在这两个区域。

转向灯、大灯和挡位文字直接绘制在油画上，无灯条底色、外框或挡位小框。首页左侧闪电芯片表示远驱控制器，右侧电池组表示 ANT 保护板。三格电芯是固定图标。未连接时按项目原有规则显示演示值或缺失标记。画作来自 [Vincent van Gogh, The Starry Night](https://commons.wikimedia.org/wiki/File:Starry_Night.webp)。


## 构建和诊断

在已配置 BK7258 SDK 的 WSL 中，从仓库根目录执行以下命令。默认 SDK 路径为 /root/bk7258，可通过 BK7258_SDK_ROOT 调整。

```bash
BK7258_THEME=starry BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_starry_install.bin" bash code/scripts/build.sh bk7258_bms_nor_install
BK7258_THEME=starry BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_starry_app.bin" bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

更换版本后请核对镜像的 SHA-256，更新 install.ps1 的哈希，再用 PowerShell 7 执行本目录的 package.ps1。生成的 ZIP 位于 firmware 目录，运行固件及压缩包按仓库规则不纳入版本控制。

LVGL 底部性能标签和每两秒的 DISPLAY、PIPE、QPROBE 输出已关闭。需要检查刷屏时，通过 115200 波特串口执行 `ap_cmd dash_frames`。返回值 sent 为累计发送帧数，perf_monitor=0 表示已关闭性能标签。启动、故障与手动测试信息仍保留。
