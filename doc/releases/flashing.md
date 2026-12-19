# PCB1_2 编译与烧录

## 星月夜 v5 Public

仅供 RevC_JLC PCB1_2 台架测试，要求主控 Flash 8 MiB、PSRAM 16 MiB、U2 16 MiB、ST77916 360 × 360。公开离线版未验证空白板安装。先核对[版本与校验](README.md)和[完整布局](../whole-ota/README.md#分区和恢复)。

1. 备份主控和 U2，确认允许替换引导分区表、CP 和 AP。主控下载区首扇区必须为空，不能有待升级包。确认 0x2FD000–0x4FCFFF 为 OTA 下载区、0x4FD000–0x4FEFFF 可写主题记录、0x510000–0x755FFF 可写动画。U2 的 0x600000–0x680FFF 和 0x800000–0xEA2FFF 会用于主题。若有冲突或不明数据，停止并先迁移。
2. 首次安装解压黑白初装 ZIP，按包内 README.txt 用 BKFIL 将唯一的物理镜像写到**主控 0x000000**，长度 0x2FD000，已含引导及分区表。不要二次加 CRC、全片擦除或写入 U2。保留 0x7FA000 起的设置和校准区。
3. 黑白首页启动后按[手机更新步骤](../../README.md#wi-fi-更新)安装 Public OTA BIN。网页不会迁移引导分区表。旧 Scene21 ZIP、BKN2 和其他配对版本无法直接升级到本版。


[固件版本与校验](README.md) · [操作图解](../showcase/guide.md) · [返回首页](../../README.md)

## 先确认硬件

适用于 [RevC_JLC 的 PCB1_2](../revc-jlc-20261128/README.md)、ST77916 360 × 360 圆屏（QSPI1）和 U2 外部 NOR。早期 WB5E 的 QSPI0 接线与本板不同。

| 现有状态 | 下一步 |
| --- | --- |
| 仪表已能正常显示目标主题 | 直接看[操作图解](../showcase/guide.md)，无需重新烧录 |
| U2 已安装配套字库 | 根据下方主题选择对应镜像 |
| 新板、空白 NOR 或字库情况不明 | [星月夜 Scene21](#星月夜-scene21-回读版)按分区写入。早期 01、32、40 五页版各用本包安装器。富春与星月夜旧六页版先核实共用字库，凯风旧八页版按内置或外置资源区分 |

共用字库在 **U2 的 0x690000**，载荷 CRC32 为 `5a1099b5`。这属于外部资源存储，不能当作应用烧录地址。通用[资源安装工程](../../code/projects/bk7258_bms_nor_install/ap/ap_main.c)会同时处理图片与字库，成功日志含 `FONT_NOR_VERIFY PASS`。完整空白板安装仍待复测，不要在已有主题的板上盲目运行通用安装器。

## 从源码构建

默认构建为离线演示版。公开源码不含 ANT 和远驱的通信及绑定实现。构建日志中的 `device links: OFF` 表示这两项已关闭。离线版无法搜索设备，首页演示读数不能用于行车。

使用独立的 [Beken SDK](https://gitee.com/bekencorp/bk_avdk_smp.git) 工作目录，已验证基线为 `bdbce61eee63ee122da54dc97cb975fc49f01ee1`。准备完整子模块、BK7258 工具链、Python 3、rsync 和 Bash。构建脚本会把工程及补丁同步到 SDK，先保存 SDK 中的自行修改。

富春与凯风新版请用[五页版构建与复现](../landscape-five/README.md#构建与复现)。以下为历史版本命令。在 Linux 或 WSL 的仓库根目录运行，将 SDK 路径改为本机目录。下列命令只生成文件。

```bash
export BK7258_SDK_ROOT=/root/bk7258
mkdir -p firmware

# 富春山居图 · 竹叶版
BK7258_THEME=fuchun BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_fuchun.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor

# 凯风快晴 · 内置资源版
BK7258_THEME=kaifeng BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_kaifeng.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor

# 凯风快晴 · 外置资源版。安装器和运行固件配套构建
BK7258_THEME=kaifeng_nor BK7258_FIRMWARE_OUTPUT="$PWD/firmware/install_kaifeng_nor.bin" \
  bash code/scripts/build.sh bk7258_bms_nor_install
# 以下运行版面向 16 MiB PSRAM，8 MiB 板请把 BK7258_PSRAM_MIB 改为 8
BK7258_THEME=kaifeng_nor BK7258_PSRAM_MIB=16 BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_kaifeng_nor.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor

# 星月夜旧六页版 · 图片安装器和运行固件需配套构建
BK7258_THEME=starry BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_starry_install.bin" \
  bash code/scripts/build.sh bk7258_bms_nor_install
BK7258_THEME=starry BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_starry_app.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

只需运行目标主题的命令。自行构建的镜像并非历史 ZIP 中的原文件。请保留对应的源码版本与校验值。

## 按主题烧录

烧录前核对主板、串口、主题、镜像类型和恢复文件。关闭占用串口的终端，使用 BKFIL，写入过程中保持供电。已有记录使用 921600 波特写入，关闭全片擦除，写后重启，串口日志为 115200 波特。

### 星月夜 Scene21 回读版

[下载星月夜 Scene21 固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-pcb1-2-20261220/BK7258-PCB1_2-001-StarryNight-Scene21-40.zip) · [SHA-256](../../releases/StarryNight/20261220-scene21/SHA256SUMS)

本节仅适用于与回读板分区相同的 PCB1_2、8 MiB 主控 Flash、16 MiB PSRAM 和 **16 MiB 外置 U2**。不要沿用早期五页版安装器。完整空白板恢复尚未验证。

先分别备份两颗 Flash，核实容量、分区和文件摘要。按包内 README.txt 区分芯片，地址为各自的物理字节偏移。只覆盖目标扇区，写后按文件原长回读核对 SHA-256。工具不能独立指定目标或会自动重新编码时请停止。

| 目标 | 文件 | 偏移 |
| --- | --- | --- |
| 外置 U2，使用独立 NOR 编程工具 | U2/base.bin | `0x600000` |
| 外置 U2 | U2/animation.bin | `0x800000` |
| 主控 | main/smooth.bin | `0x420000` |
| 主控 | main/planes.bin | `0x5E2000` |
| 主控，最后写入，包含引导、CP 和 AP | main/scene21-app.bin | `0x000000` |

原板启动日志为 `KF_NOR crc=501eb7a2`、`DETAIL_READY smooth=1`、`RIM_READY planes=2069`、`DUAL_WORKER cpu=2`、`TAP_READY retries=0`、`TAP_CHECK mismatch=0`。演示读数不能用于行车。

### 富春与凯风五页版

[下载 32 富春山居图](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip) · [下载 40 凯风快晴](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip)

仅适用于 PCB1_2、ST77916、16 MiB PSRAM、8 MiB U2。新版各用独立资源，不需要另装共用字库。**不能沿用旧六页或八页的安装脚本、AP 分区镜像或其他主题的资源。** 先备份主控和 U2，再核对同一个包的 ZIP 与两个镜像的 SHA-256。

| 主题 | 资源载荷 CRC32 | 校验 |
| --- | --- | --- |
| 32 富春山居图 | `5f5ac680` | [SHA-256](../../releases/Fuchun/20261218-five/SHA256SUMS) |
| 40 凯风快晴 | `fcd2b456` | [SHA-256](../../releases/Kaifeng/20261218-five/SHA256SUMS) |

1. 从主控地址 `0x0` 写入 `01-install-u2.bin`。这会覆盖 U2 自 `0x600000` 起的主题资源。等待串口 `KF_NOR_VERIFY PASS`，核对上表 CRC32。失败或不符时停止并检查日志。
2. 从主控地址 `0x0` 单独写入同包的 `02-all-app.bin`。两份镜像不可拼接。换主题时重新安装对应资源。
3. 保持车辆静止，检查画面、五页翻页与长按返回。核对设备连接、传感器、亮度与重启后设置。新版尚未上板或实车验证。

### 富春山居图

以下仅适用于旧六页版。

山水和竹叶资源在程序内。完整的 `all-app_fuchun.bin` 从主控地址 `0x0` 写入。归档中的 `ap-at-165000.bin` 仅用于匹配分区布局的 AP 更新，起始物理地址为 `0x165000`。**切勿混用两种镜像和地址**。定版实板回读核对覆盖 AP 更新，详见[富春记录](../bk7258-fuchun-20261214/RELEASE.md)。

### 凯风快晴

以下仅适用于旧八页版。

**内置版**直接将完整镜像 `all-app_kaifeng.bin` 从主控地址 `0x0` 写入。新版内置和外置构建均无需共用字库。

**外置版**运行镜像默认使用 16 MiB PSRAM。容量未确认或仅有 8 MiB 时，指定 `BK7258_PSRAM_MIB=8`。切换容量须同时更新 CP 和 AP，单独刷 AP 会让两核使用不同的堆地址。[查看内存布局和实测](../bk7258-psram16-20261215/README.md)。

外置版使用独立资源包。安装器会覆盖 U2 从 `0x600000` 开始的图像数据，与星月夜共用起始位置。先保存原应用及原资源。切回星月夜时须重新安装其配套图片。

1. 从主控地址 `0x0` 写入完整安装器 `install_kaifeng_nor.bin`，等待串口报告 `KF_NOR_VERIFY PASS`，核对 CRC32 与本次构建的 `KFNR` 输出一致。失败时先检查资源区和串口日志。
2. 从主控地址 `0x0` 写入完整运行镜像 `all-app_kaifeng_nor.bin`。资源完全相同的应用更新可跳过第一步。`kaifeng_nor.bin` 是 U2 数据，不能作为主控运行镜像烧录。
3. 重启后确认日出进度画面进入首页，日志出现 `KF_NOR rc=0` 和 `FIRST_HOME_FRAME`。红叉表示加载失败。实测所用的分区写入与校验见[外置版记录](../bk7258-kaifeng-nor-20261215/README.md)。

### 43～108 号独立主题

[按编号下载并核对校验清单](round66.md)

适用 PCB1_2、ST77916 360 × 360 圆屏、16 MiB PSRAM 和 8 MiB U2。沿用凯风快晴外置版的主题区，不依赖通用 U2 字库。**尚未上板或实车验证。**

1. 先备份主控和 U2，按主题编号核对 ZIP 与包内镜像的 SHA-256。解压后阅读 `README.txt`，确认主题名称与 U2 CRC32。
2. 从主控地址 `0x0` 烧录 `01-install-u2.bin`。它会覆盖 U2 从 `0x600000` 开始的主题资源。等待串口输出 `KF_NOR_VERIFY PASS`，核对 CRC32。校验失败时停止，检查资源或恢复备份。仅当现有 U2 数据已确认完全相同时才可跳过。
3. 从主控地址 `0x0` 烧录**同一 ZIP** 的 `02-all-app.bin`，随后重启。两个文件均为完整主控镜像，分两次烧录，请勿拼接或跨编号混用。第 7 页设置动效满幅速度，第 8 页查看驻车姿态。

### 星月夜五页版

[下载星月夜五页固件包](https://github.com/ndsl95/BK7258/releases/download/starry-five-flow-pcb1-2-20261218/BK7258-PCB1_2-001-StarryNight-5-Flow.zip) · [五页操作与预览](../starry-five/firmware/README.md) · [SHA-256 校验清单](../../releases/StarryNight/20261218-flow/SHA256SUMS)

适用 PCB1_2、ST77916 360 × 360、16 MiB PSRAM 和 8 MiB U2。先备份主控和 U2，核对 ZIP 与包内两个镜像的 SHA-256。五页版已编译和模拟，尚未上板验证。

1. 从主控地址 `0x0` 写入 `01-install-u2.bin`，它会覆盖 U2 自 `0x600000` 起的主题资源。等待串口输出 `KF_NOR_VERIFY PASS`，确认 CRC32 为 `501eb7a2`。失败时停止并检查日志。已核实 U2 与 12 月 17 日五页或八页日轮版资源完全相同的设备可跳过这一步。
2. 从主控地址 `0x0` 单独写入同包的 `02-all-app.bin`。不要拼接镜像或使用旧六页版脚本。
3. 检查五页正反转和长按回首页。进入「设置菜单 → 显示设置」，调整亮度后取消，再保存一次并重启核实。

### 星月夜八页版

[下载 01 星月夜八页固件包](https://github.com/ndsl95/BK7258/releases/download/starry-pcb1-2-20261217/BK7258-PCB1_2-001-StarryNight-20261217.zip)

[01 星月夜 · 八页日轮版](../starry-20261217/README.md)使用 PCB1_2、16 MiB PSRAM 和 8 MiB U2，无需通用 U2 字库。先备份主控和 U2，核对[新版校验清单](../../releases/StarryNight/20261217/SHA256SUMS)。

1. 从主控地址 `0x0` 写入 `01-install-u2.bin`，将覆盖 U2 从 `0x600000` 开始的主题资源。等待串口出现 `KF_NOR_VERIFY PASS`，核对 CRC32 为 `501eb7a2`。失败时停止并检查日志。
2. 从主控地址 `0x0` 写入同包的 `02-all-app.bin`。两个完整镜像分开使用，不拼接。请勿使用旧六页版安装脚本或其他主题资源。

### 星月夜

以下仅适用于 2026-12-12 旧六页版。

1. 从地址 `0x0` 写入配套的 `all-app_starry_install.bin`。安装期间无仪表界面。
2. 等待串口出现 `STARRY_VERIFY PASS home=888c0895 bms=7d3e28ef`。若出现 `ASSET_NOR_VERIFY FAIL` 或未确认成功，先排查外部资源，暂停下一步。
3. 从地址 `0x0` 写入同版本的 `all-app_starry_app.bin`，重启后检查首页和电芯页。

已有完整历史 ZIP 时，可按[星月夜安装说明](../bk7258-starry-deploy-20261212/README.md)使用包内的 PowerShell 脚本。脚本内置镜像哈希，不能与其他版本混搭。

## 首次启动检查

转动滚轮走完全部页面（星月夜五页版共五页，凯风快晴、星月夜八页日轮版和 43～108 号各八页，富春和星月夜旧版各六页），检查文字与底图。确认首页演示正常，再试一次显示设置保存和重启。富春或星月夜旧版缺字先查共用字库，旧版星月夜底图异常先核对两处图像校验和应用版本。各版本操作见[图解](../showcase/guide.md)。
