# BK7258 主题固件编译指南

[首页](../../README.md) · [一键构建脚本](../../code/scripts/build_starry_r2.sh) · [分区与恢复](../whole-ota/README.md) · [原生主题开发](../../code/tools/theme_compiler/AGENT.md)

需要连接 BMS 或远驱设备时，先按 [Rust 双协议指南](../rust-build/README.md)预检和验收。私有通信版设置 `export BK7258_REQUIRE_RUST=1`。公开离线版请明确设置 `export BK7258_REQUIRE_RUST=0 BK7258_PROTOCOL_DIR=""`，避免读取本地私有配置。

## 给 Agent 的任务入口

可直接交给 Agent 的任务示例

> 按本指南为 PCB1_2 构建 001 星月夜 R2 离线版。先核对 SDK 提交、板型和配对来源，再从原始资源生成黑白初装与手机 OTA。检查两个接收端、四段资源和 SHA256SUMS。只交付 ready 目录并列出文件用途和未验证项，不刷板、不上传密钥。

先运行 `git status -sb` 和 `python3 code/scripts/theme_catalog.py list`。确认板型、主题编号、目标格式和现有设备的配对来源。只编译时无需连接设备。以下步骤不刷板、不发布、不会搜索或连接蚂蚁保护板和远驱控制器。

| 目标 | 使用的入口 | 可交付文件 |
| --- | --- | --- |
| 001 星月夜 Scene21，黑白初装后用手机升级 | 本文的 R2 脚本 | 同一把本地密钥配套的初装镜像和整机 OTA 包 |
| 用户已经安装 GitHub v5 Public，只需升级 | [下载配套 Public R2](../releases/README.md) | 已发布的 R2 Public BIN。自编译的 Local 包不能替代 |
| 修改 032 富春山居图、040 凯风快晴或其他已登记主题 | 下方的目录工具 | 串口安装 ZIP、Wi-Fi OTA BIN 和校验清单 |
| 从一幅画新建五页主题 | 下方的原生 C 工程 | 可编辑源码、预览、串口安装 ZIP 和 Wi-Fi OTA BIN |

**只有星月夜 001 做了 Scene21 专项优化。** R2 脚本固定为 001，不能通过改编号或改扩展名把其他主题变成整机 OTA 包。需要已有硬件工程的 RevC_JLC PCB1_2、8 MiB 主控 Flash、16 MiB PSRAM、16 MiB U2 和 360×360 ST77916。容量或屏幕不同，先核对板级配置。

## 准备环境

在 Linux x86-64 或 WSL2 的 Linux 文件系统中运行。示例将源码、独立 SDK 和输出分开放在用户目录，路径不要含空格。已有仓库可跳过对应的 clone。SDK 构建会修改 SDK 内的工程、显示驱动和配置，勿与其他项目共用工作目录。

```bash
git clone https://github.com/ndsl95/BK7258.git "$HOME/BK7258"
export BK7258_SDK_ROOT="$HOME/bk7258-theme-sdk"
git clone https://gitee.com/bekencorp/bk_avdk_smp.git "$BK7258_SDK_ROOT"
git -C "$BK7258_SDK_ROOT" checkout --detach bdbce61eee63ee122da54dc97cb975fc49f01ee1
git -C "$BK7258_SDK_ROOT" submodule update --init --recursive
cd "$HOME/BK7258"
git status -sb
```

先按该 SDK 的 `README_CN.md` 准备 Armino Linux 环境和 Arm GNU 工具链。SDK 自带的 `tools/env_tools/setup/armino_env_setup.sh` 会修改系统依赖，请在独立开发环境中审阅后按需安装。实测工具链为 `/opt/gcc-arm-none-eabi-10.3-2021.10/bin/arm-none-eabi-gcc`。已有可用 SDK 时不要重复安装。另需 Bash、Git、GCC、Make、CMake、Ninja、rsync、patch、flock、OpenSSL 开发头文件及 Node.js。不要使用关闭断言的 Python 优化模式。

以下为 Ubuntu 补充依赖示例。沿用 SDK 的 Python 依赖，另装生成资源和验证所需的库。实测 Python 3.10.12、NumPy 2.2.6、Pillow 12.3.0 和 Node.js 24.19.0。

```bash
sudo apt-get install build-essential cmake ninja-build rsync patch util-linux libssl-dev python3-pip
# 若已有匹配的 Python 库或 Node.js，可省略对应依赖。
DEPS="$HOME/.local/share/bk7258-theme-deps"
python3 -m pip install --target "$DEPS" numpy==2.2.6 Pillow==12.3.0 nodejs-wheel==24.19.0
export PYTHONPATH="$DEPS${PYTHONPATH:+:$PYTHONPATH}"
export PATH="$DEPS/nodejs_wheel/bin:$PATH"
python3 -c 'import numpy, PIL; print(numpy.__version__, PIL.__version__)'
node --version
/opt/gcc-arm-none-eabi-10.3-2021.10/bin/arm-none-eabi-gcc --version
python3 code/scripts/theme_catalog.py list
```

## 一次编译生成两种安装包

以下命令在仓库根目录执行，先按上文设置 `BK7258_SDK_ROOT`。同一套 SDK 每次只跑一个构建。构建不会打开串口。请先审阅第三方 C 源码和安装脚本，模拟器会在电脑上执行主题代码。

**已有主题**可直接选编号。以 032 富春山居图为例，换成 001 即构建星月夜。默认输出在 `build/delivery/32/`，也可用 `--output` 指定新目录。

```bash
python3 -B code/scripts/theme_catalog.py build 32
(cd build/delivery/32 && sha256sum -c SHA256SUMS)
```

**自定义主题**可从 040 凯风快晴创建工程。只在新建时运行 init，再修改 `build/river/theme.c`。若已有工程，直接执行 build。详见[主题接入说明](../../code/tools/theme_compiler/AGENT.md)。

```bash
python3 -B code/tools/theme_compiler/agent.py init build/river --base 40
# 修改 theme.c 后运行
python3 -B code/tools/theme_compiler/agent.py build build/river
OUT=build/projects/river/build
(cd "$OUT" && sha256sum -c SHA256SUMS)
python3 -B code/tests/serial_delivery.py "$OUT/Serial-Install.zip"
```

最后一条命令用模拟 Flash 和实际写入程序的 C 逻辑测试可信安装包，不会连接设备。自定义工程另有页面预览和 `manifest.json`。每次交付只取本次构建成功且校验通过的文件，避免混入旧产物。

| 文件 | 交给谁 | 用途 |
| --- | --- | --- |
| `Serial-Install.zip` | Windows 电脑 | 首装或换配对时完整解压，选择 COM 后自动写入主控和 U2 |
| `WiFi-OTA.bin` | 手机 | 已安装兼容接收端，后续更新主程序和配套资源 |
| `SHA256SUMS` | 编译者 | 核对输出文件是否完整 |

两个 Python 入口默认共用 `~/.local/share/bk7258/local-ota.key`，首次自动创建。请私下备份，换电脑时用 `export BK7258_OTA_KEY=/绝对路径/local.key` 指向原来的 32 字节二进制文件。**密钥丢失或更换后需要重新串口安装。** 已发布的 Public 和私有设备有各自的配对材料。不要提交密钥、备份或自编译固件。原 `agent.py build` 增加 `--legacy` 可生成旧安装器、应用和 U2 文件，不能混用两种流程。

## Windows 串口安装

**实验功能，尚未上板验证。** 仅限上述 PCB1_2，需空白主控或与安装包引导和分区表一致的 v5 主控。安装会覆盖原主程序、下载区和主题选择记录。先单独备份 U2，确认可以覆盖相应资源。主控自动备份不能恢复 U2。

1. 安装 Python 3.10 以上版本、Beken BKFIL 和串口驱动。执行 `py -3 -m pip install pyserial`。BKFIL 的 `bk_loader.exe` 需自行安装，可配置环境变量 `BK_LOADER` 为其完整路径。
2. 使用支持自动复位的串口连接，关闭串口监控，保持稳定供电。完整解压 ZIP，可先执行 `py -3 install.py --check` 仅校验文件。
3. 双击 `Install.cmd`，按提示指定工具路径，从列表选序号或 COM 名称，核对后再次输入端口名确认。无需手填地址或逐个选 BIN。
4. 工具以 921600 波特率读取 8 MiB 主控，备份和日志保存在 `%USERPROFILE%\BK7258-backup-*`。引导不匹配、下载首扇区非空或主题记录未知都会停止。
5. 工具写入临时程序，经主控下载区分批传送 U2 基础图（`0x600000`）。星月夜另有四批 U2 动画（从 `0x800000` 开始）和主控天空、表盘资源。每批核对地址、长度和回读 CRC，完成后才写正式程序，初始化主题记录并回读检查。等待多次自动复位，直至串口出现 `THEME_CHECK ok`。

**中断不会自动还原。** 写入后断电可能留下临时程序或部分资源。若超时，先查 `loader.log`、屏幕及 115200 串口日志，确认是否已正常启动。必要时使用本板备份恢复相互匹配的主控与 U2，避免整片擦除或写入其他设备的校准数据。不要把 ZIP 内部的中间文件单独烧录。

## 手机 Wi-Fi 更新

首次用同一套新工具生成的串口包安装。以后用相同配对文件重新编译，手机只需复制 `WiFi-OTA.bin`。停车后按住滚轮上电进入维护页，五页版也可从「主题设置 → 更新主题」进入。连接屏幕上的热点（密码 `12345678`），打开 [http://192.168.10.1/](http://192.168.10.1/)，选择 BIN，输入屏幕 PIN。保持供电，等写入、重启和自检结束。

新版接收端按包格式选择写入范围。星月夜沿用 `BK21OTA5` 四段资源，其他主题使用 `BK21OTA6`，只写基础图和主程序，跳过星月夜的专用动画区。旧接收端不识别精简格式。选择一次主题更新会替换当前安装的主题，不能同时保存多套自定义主题。

## 单独构建星月夜 R2

在同一终端执行，确保 `BK7258_SDK_ROOT` 已设置。首次使用全新目录，脚本自动生成 32 字节的本地配对材料。

```bash
cd "$HOME/BK7258"
unset BK7258_OTA_KEY
export BK7258_REQUIRE_RUST=0 BK7258_PROTOCOL_DIR=""  # 公开离线示例
OUT="$HOME/bk7258-builds/starry-r2-01"
bash code/scripts/build_starry_r2.sh "$OUT" && (cd "$OUT/ready" && sha256sum -c SHA256SUMS)
```

已安装自己编译的黑白版时，下一次构建必须复用对应的 `local.key`。保留原输出目录，另选新目录。示例沿用第一次的配对材料。

```bash
BK7258_OTA_KEY="$HOME/bk7258-builds/starry-r2-01/local.key" \
  bash code/scripts/build_starry_r2.sh "$HOME/bk7258-builds/starry-r2-02"
```

只交付本次成功生成的 **ready** 目录。不要把整个输出目录或 SDK 打包。配对文件、测试程序、SDK 生成头和调试日志留在本地。嵌入固件的共享测试配对材料无法提供生产级签名保护。

| ready 文件 | 用途 |
| --- | --- |
| `Serial-Install.zip`、`WiFi-OTA.bin` | 串口直接安装星月夜或手机上传。手机包与下方带版本名的 OTA 文件内容一致 |
| `Basic-v5-R2-Local-0x000000.bin` | 3,133,440 字节，已含引导、分区表、CP、AP 和物理 CRC。仅用于主控串口初装 |
| `StarryNight-v5-R2-Local-OTA.bin` | 手机网页上传，含主程序和四段资源。不要直接烧入主控或 U2 |
| `SHA256SUMS` | 在 ready 中运行 `sha256sum -c SHA256SUMS`。时间戳、密钥和工具链会影响整包摘要 |

脚本先执行基础回归和 U2 素材测试，再从仓库原画和 C 源码重建 [Scene21](../performance/starry-night/scene21.md) 并核对摘要。随后按 basic、starry 的顺序构建并保留各自的 RBL、map 和接收端测试程序。两份基础包必须相同，两份日志的 `verified device backend` 都应与目标一致，私有版为 `rust-low-stack`，公开离线版为 `offline`。最终执行故障注入、两次 HTTP 接收模拟和镜像身份检查。只有全部通过才出现 `ready/`。同一 SDK 禁止并发编译。

## 验证过的构建路径

使用上面的独立 SDK 基线。以下均为编译与主机模拟，未连接实物烧录。USB 自动复位、实际 U2 写入、电源中断恢复和屏幕显示仍需实板验收。

| 路径 | 本次结果 |
| --- | --- |
| 001 星月夜 | 重建 Scene21，两个接收端通过 HTTP 上传模拟。串口模拟完成 1 批基础图、4 批动画及主控天空和表盘回读 |
| 032 富春山居图 | 目录入口生成两种包，精简 OTA 接收和单批 U2 模拟安装通过 |
| 040 自定义工程 | 从模板新建，修改 theme.c 动效触发车速，再执行预览、编译、SHA-256 校验和模拟安装。新版黑白及星月夜接收端均通过该精简包的主机上传测试 |
| Windows 与串口交互 | Windows 解压自定义 ZIP 后运行 `install.py --check` 通过。模拟 COM 选口、取消、端口消失、BKFIL 报错和启动回退均符合预期 |
| 异常路径 | 模拟校验失败、批次应答不符、下载区占用和未知主题记录，均停止安装。其他编号需各自验收 |

## R2 验收与故障定位

1. **编译前**记录源码提交、SDK 提交和依赖版本。资源失败先看 `scene.log`，核对原始素材、Node、NumPy 和 Pillow。不要跳过 [Scene21 摘要校验](../../code/tools/theme_compiler/smooth/scene21.json) 或拷贝旧资源凑包。
2. **编译后**查看 `pre.log`、`basic.log` 和 `starry.log`。检查两核链接余量和上面的后端标识。失败时从第一条编译错误排查，保留失败目录，换新输出目录重试。不要交付 `staging`、中间 `basic.bin`、`starry.bin` 或 SDK 的 `app_pack.rbl`。
3. **获得刷板授权后**先备份主控和 U2，按[烧录说明](../releases/flashing.md#星月夜-v5-public)核对所有占用区及下载区首扇区。Local 初装镜像用 BKFIL 写主控 0x000000，不二次加 CRC，不全片擦除。黑白首页进入「主题设置 → 更新主题」，手机连接仪表热点（密码 `12345678`），打开 http://192.168.10.1/ 并用本次六位 PIN 上传同组 Local OTA。全程保持供电。
4. **实机验收**串口 115200，核对 `OTA_APPLY ok=1` 后自动重启，出现 `OTA_GUARD v5-R2`、`U2_ART rc=0`、`KF_NOR rc=0`、`ANIMATION_CHECK`、`TAP_CHECK mismatch=0` 和 `THEME_CHECK ok`，再检查五页导航、切回黑白及重启记忆。网页上传 100% 不代表写入成功。
5. **重复上传**相同资源预期跳过 1828 个 U2 扇区。若出现 `op=unstable`，保留地址、次数和降频日志。等待明确成功或返回维护页后再处理。见[复读保护记录](../ota-u2-retry/README.md)。主题回退只能切回内置黑白，主程序损坏仍需串口恢复。

给用户报告时分开列出源码版本、构建结果、产物与校验值、主机测试、上板结果。没有刷板时注明“未上板”，不能把编译成功当成实机通过。
