BK7258 PCB1_2 · 本地配对固件 · 串口安装（实验版，尚未上板验证）
仅适用于 8 MiB 主控、16 MiB U2、16 MiB PSRAM、ST77916 圆屏。仅台架测试。
请先备份 U2。此工具自动备份主控，不能恢复已经覆盖的 U2。须确认允许替换主程序、
下载区、主题记录、U2 基础图，以及星月夜的额外动画。保留供电，关闭其他串口程序。
需要支持自动复位的串口线、Windows Python 3.10+、pyserial 和 Beken BKFIL 的 bk_loader.exe。
先运行 py -3 -m pip install pyserial。解压整个 ZIP，双击 Install.cmd，按提示选择
bk_loader.exe 路径、COM 口并确认。也可运行 python install.py --loader 完整路径。
不要单独烧录 app.bin、bridge.bin 或 WiFi-OTA.bin。安装包含多次自动重启，等待自检结果。
主控备份在用户主目录 BK7258-backup-*，含设备设置，请勿公开。失败时保存日志并停止。
仅校验包可运行 python install.py --check，不需要设备。
以后用同一把本地配对密钥生成的 WiFi-OTA.bin 更新。按住滚轮上电进入 WiFi 维护页。
连接屏幕所示热点，手机打开 http://192.168.10.1/ ，选择 BIN 并输入屏幕确认码。
此包与 GitHub Public、私有设备和其他密钥的自编译接收端不通用。
