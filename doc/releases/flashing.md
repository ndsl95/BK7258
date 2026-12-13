# PCB1_2 编译与烧录

[固件版本与校验](README.md) · [操作图解](../showcase/guide.md) · [返回首页](../../README.md)

## 先确认硬件

适用于 [RevC_JLC 的 PCB1_2](../revc-jlc-20261128/README.md)、ST77916 360 × 360 圆屏（QSPI1）和 U2 外部 NOR。早期 WB5E 的 QSPI0 接线与本板不同。

| 现有状态 | 下一步 |
| --- | --- |
| 仪表已能正常显示目标主题 | 直接看[操作图解](../showcase/guide.md)，无需重新烧录 |
| U2 已安装配套字库 | 根据下方主题选择对应镜像 |
| 新板、空白 NOR 或字库情况不明 | 先核实共用字库。三款应用都依赖它，星月夜图片安装器也不会补写字库 |

共用字库在 **U2 的 0x690000**，载荷 CRC32 为 `5a1099b5`。这属于外部资源存储，不能当作应用烧录地址。通用[资源安装工程](../../code/projects/bk7258_bms_nor_install/ap/ap_main.c)会同时处理图片与字库，成功日志含 `FONT_NOR_VERIFY PASS`。完整空白板安装仍待复测，不要在已有主题的板上盲目运行通用安装器。

## 从源码构建

默认构建为离线演示版。公开源码不含 ANT 和远驱的通信及绑定实现。构建日志中的 `device links: OFF` 表示这两项已关闭。第 3、4 页的搜索按钮不可用，首页演示读数不能用于行车。

使用独立的 [Beken SDK](https://gitee.com/bekencorp/bk_avdk_smp.git) 工作目录，已验证基线为 `bdbce61eee63ee122da54dc97cb975fc49f01ee1`。准备完整子模块、BK7258 工具链、Python 3、rsync 和 Bash。构建脚本会把工程及补丁同步到 SDK，先保存 SDK 中的自行修改。

在 Linux 或 WSL 的仓库根目录运行，将 SDK 路径改为本机目录。下列命令只生成文件。

```bash
export BK7258_SDK_ROOT=/root/bk7258
mkdir -p firmware

# 富春山居图 · 竹叶版
BK7258_THEME=fuchun BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_fuchun.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor

# 凯风快晴 · 火山版
BK7258_THEME=kaifeng BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_kaifeng.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor

# 星月夜 · 图片安装器和运行固件需配套构建
BK7258_THEME=starry BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_starry_install.bin" \
  bash code/scripts/build.sh bk7258_bms_nor_install
BK7258_THEME=starry BK7258_FIRMWARE_OUTPUT="$PWD/firmware/all-app_starry_app.bin" \
  bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
```

只需运行目标主题的命令。自行构建的镜像并非历史 ZIP 中的原文件。请保留对应的源码版本与校验值。

## 已装共用字库的仪表

烧录前核对主板、串口、主题、镜像类型和恢复文件。关闭占用串口的终端，使用 BKFIL，写入过程中保持供电。已有记录使用 921600 波特写入，关闭全片擦除，写后重启，串口日志为 115200 波特。

### 富春山居图

山水和竹叶资源在程序内。完整的 `all-app_fuchun.bin` 从主控地址 `0x0` 写入。归档中的 `ap-at-165000.bin` 仅用于匹配分区布局的 AP 更新，起始物理地址为 `0x165000`。**切勿混用两种镜像和地址**。定版实板回读核对覆盖 AP 更新，详见[富春记录](../bk7258-fuchun-20261214/RELEASE.md)。

### 凯风快晴

山景、数字和动画资源随程序编译，无需单独安装主题图片。完整镜像 `all-app_kaifeng.bin` 从主控地址 `0x0` 写入。此次实板只更新了已核对分区的 AP 区，见[验证范围](../bk7258-kaifeng-20261214/RELEASE.md)。

### 星月夜

1. 从地址 `0x0` 写入配套的 `all-app_starry_install.bin`。安装期间无仪表界面。
2. 等待串口出现 `STARRY_VERIFY PASS home=888c0895 bms=7d3e28ef`。若出现 `ASSET_NOR_VERIFY FAIL` 或未确认成功，先排查外部资源，暂停下一步。
3. 从地址 `0x0` 写入同版本的 `all-app_starry_app.bin`，重启后检查首页和电芯页。

已有完整历史 ZIP 时，可按[星月夜安装说明](../bk7258-starry-deploy-20261212/README.md)使用包内的 PowerShell 脚本。脚本内置镜像哈希，不能与其他版本混搭。

## 首次启动检查

转动滚轮走完六页，检查文字与底图。确认首页演示正常，再试一次第 6 页保存和重启。缺字先查共用字库，星月夜底图异常先核对两处图像校验和应用版本。各版本操作见[图解](../showcase/guide.md)。
