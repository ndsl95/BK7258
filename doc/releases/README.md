# 固件版本与校验

[返回首页](../../README.md) · [编译与烧录](flashing.md) · [版本记录](changelog.md) · [GitHub Releases](https://github.com/ndsl95/BK7258/releases)

## 2026-12-20 · 星月夜 v5 Public

**[下载星月夜 v5 手机 OTA 包（BIN，10.93 MiB）](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-pcb1-2/StarryNight-Scene21-WiFi-OTA-v5-Public.bin)** · [首次安装用黑白固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-ota-v5-pcb1-2/BK7258-PCB1_2-Basic-v5-Public.zip) · [SHA-256](../../releases/StarryNight/20261220-ota-v5/SHA256SUMS)

[GitHub 预发布版](https://github.com/ndsl95/BK7258/releases/tag/starry-scene21-ota-v5-pcb1-2) · [初次安装](flashing.md#星月夜-v5-public) · [手机操作](../../README.md#wi-fi-更新) · [启动自检及实测](../whole-ota/README.md)

仅适用于 8 MiB 主控 Flash、16 MiB PSRAM 和 16 MiB U2 的 PCB1_2。先用串口安装配套的黑白 Public 版，再用手机上传 Public OTA BIN。两份 Public 固件均保留设备页面，不提供蚂蚁保护板和远驱控制器的搜索、绑定、连接或数据读取。开发者可自行实现接入。公开离线版本与配对测试版使用不同配对材料。公开版通过主机测试，待单独上板复测。

## 2026-12-20 · 星月夜 Scene21 实板回读版

[下载星月夜 Scene21 固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-scene21-pcb1-2-20261220/BK7258-PCB1_2-001-StarryNight-Scene21-40.zip) · [预发布记录](https://github.com/ndsl95/BK7258/releases/tag/starry-scene21-pcb1-2-20261220) · [SHA-256](../../releases/StarryNight/20261220-scene21/SHA256SUMS) · [分区写入说明](flashing.md#星月夜-scene21-回读版)

仅星月夜做了专项优化，其他 107 套尚未优化。回读版需要 **16 MiB PSRAM 和 16 MiB U2**。主控与外置 NOR 需分别写入，未验证空白板完整恢复。 本包不含一键安装器。下方 12 月 18 日流动星空版保留供旧版使用。

## 2026-12-18 · 富春山居图与凯风快晴五页版

[GitHub 预发布版](https://github.com/ndsl95/BK7258/releases/tag/landscape-five-pcb1-2-20261218) · [按键、动图与构建](../landscape-five/README.md) · [烧录步骤](flashing.md#富春与凯风五页版)

| 主题 | 独立固件 | 界面 | 校验 |
| --- | --- | --- | --- |
| 32 富春山居图 | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-032-Fuchun-5.zip) | [动态预览](../landscape-five/32/32.png) · [操作图](../landscape-five/32/navigation.png) | [SHA-256](../../releases/Fuchun/20261218-five/SHA256SUMS) |
| 40 凯风快晴 | [下载固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/landscape-five-pcb1-2-20261218/BK7258-PCB1_2-040-Kaifeng-5.zip) | [动态预览](../landscape-five/40/40.png) · [操作图](../landscape-five/40/navigation.png) | [SHA-256](../../releases/Kaifeng/20261218-five/SHA256SUMS) |

适用 PCB1_2、ST77916、16 MiB PSRAM 和 8 MiB U2。每套均含配套资源安装器和运行固件。两份公开 ZIP 及包内文件均已下载核验。SDK 编译和 LVGL 主机模拟通过，尚未上板或实车验证。

## 2026-12-18 · 01 星月夜五页流动星空版

[下载独立固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-five-flow-pcb1-2-20261218/BK7258-PCB1_2-001-StarryNight-5-Flow.zip) · [GitHub 预发布版](https://github.com/ndsl95/BK7258/releases/tag/starry-five-flow-pcb1-2-20261218) · [动态预览](../starry-five/firmware/README.md) · [SHA-256](../../releases/StarryNight/20261218-flow/SHA256SUMS) · [安装步骤](flashing.md#星月夜五页版)

新增随速星光、卷云、天空和山脊笔触、村庄光影。保护板和控制器各有搜索与选择页，每页最多 4 台。适用 PCB1_2、ST77916、16 MiB PSRAM 和 8 MiB U2。U2 资源沿用前版。编译和 LVGL 主机模拟通过，公开 ZIP 已下载并逐项核对 SHA-256，尚未上板或实车验证。

## 2026-12-17 · 01 星月夜五页日轮版

[下载独立固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-five-pcb1-2-20261217/BK7258-PCB1_2-001-StarryNight-5.zip) · [GitHub 预发布版](https://github.com/ndsl95/BK7258/releases/tag/starry-five-pcb1-2-20261217) · [原版动态预览](https://github.com/ndsl95/BK7258/blob/697d61d82d789f08c80ef517c183a41957d55ce0/doc/starry-five/firmware/README.md) · [SHA-256](../../releases/StarryNight/20261217-five/SHA256SUMS) · [原版安装步骤](https://github.com/ndsl95/BK7258/blob/697d61d82d789f08c80ef517c183a41957d55ce0/doc/releases/flashing.md#星月夜五页版)

主仪表、电芯详情、车辆状态、驻车状态和设置菜单循环翻页。长按 0.7 秒后松开回首页。适用 PCB1_2、ST77916、16 MiB PSRAM 和 8 MiB U2。已编译并通过 LVGL 主机模拟，公开 ZIP 已下载并核对校验值。尚未上板或实车验证。

## 2026-12-17 · 53 套主题车速指针

[下载指针版](https://github.com/ndsl95/BK7258/releases/tag/round53-pointers-pcb1-2-20261217) · [按编号核对 SHA-256](round66.md) · [查看指针](../showcase/round66/README.md#车速指针)

43～60、62～66、79～108 号更新运行固件和动态预览，53 个公开 ZIP 均已下载并核对 SHA-256。沿用对应主题原版 U2 资源与安装器，硬件要求及[烧录步骤](flashing.md#43108-号独立主题)不变。已通过 LVGL 主机模拟，未上板或实车验证。

## 2026-12-17 · 01 星月夜八页日轮版

[下载独立固件 ZIP](https://github.com/ndsl95/BK7258/releases/download/starry-pcb1-2-20261217/BK7258-PCB1_2-001-StarryNight-20261217.zip) · [GitHub 预发布版](https://github.com/ndsl95/BK7258/releases/tag/starry-pcb1-2-20261217) · [历史记录](../starry-20261217/README.md) · [SHA-256](../../releases/StarryNight/20261217/SHA256SUMS) · [安装步骤](flashing.md#星月夜八页版)

适用 PCB1_2、ST77916 圆屏、16 MiB PSRAM 和 8 MiB U2。使用同包专用安装器，资源 CRC32 为 `501eb7a2`。已独立编译、完成 LVGL 主机模拟并回读公开附件，尚未上板或实车验证。请勿使用旧六页版脚本。

## 2026-12-17 · 43～108 号预发布版

[原版 66 个 ZIP 与校验记录](https://github.com/ndsl95/BK7258/blob/e16d185fe533fe8f4ad33aa4f397b4c0d120a4e9/doc/releases/round66.md) · [GitHub Releases](https://github.com/ndsl95/BK7258/releases/tag/round66-pcb1-2-20261217) · [安装步骤](flashing.md#43108-号独立主题)

适用于 PCB1_2、ST77916 圆屏、16 MiB PSRAM 和 8 MiB U2。各主题使用配套资源安装器，无需另装通用 U2 字库。独立编译、LVGL 主机模拟与 66 个公开附件下载校验均已完成，实板和实车验证待完成。

## 本地历史归档

**2026-12-14**　以下两份 PCB1_2 固件包保存在本地，仓库提供源码、资源和校验清单。清单用于识别已有的归档，尚无这两个版本的公开下载附件。

| 主题 | 归档名称 | 内容与状态 |
| --- | --- | --- |
| [富春山居图](../bk7258-fuchun-20261214/RELEASE.md) | `Fuchun-PCB1_2-20261214.zip` | 竹叶版定版，包含完整镜像、AP 分区镜像、字库和校验脚本。[SHA-256](../../releases/Fuchun/SHA256SUMS) |
| [星月夜](../bk7258-starry-night-20261212/README.md) | `BK7258-PCB1_2-StarryNight.zip` | 12 月 12 日历史包，包含图片安装器、运行固件和配套脚本。未包含 12 月 14 日的绑定更新。[SHA-256](../../releases/StarryNight/SHA256SUMS) |

## 校验归档

在 ZIP 所在目录使用 PowerShell。例如校验富春包时运行

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\Fuchun-PCB1_2-20261214.zip
```

将结果与对应清单中同名 ZIP 的值逐位对照。解压后可继续核对清单中列出的镜像，富春包也可在包含 `verify.py` 的目录运行 `python verify.py`。若不一致，请先检查包名、版本和来源。

清单只对应所列归档。自行构建时，时间戳等信息会影响散列值。星月夜旧六页版应使用同包脚本与镜像，其他版本的安装脚本可能校验失败。

## 发布约定

每个包仅包含一个主题。后续发布时按主板、主题和日期区分版本，把 ZIP 作为 GitHub Releases 附件，在 [releases](../../releases/) 下保留校验清单，并在本页记录外部字库要求、验证范围和下载链接。
