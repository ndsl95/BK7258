# BK7258 主题固件编译指南

[首页](../../README.md) · [一键构建脚本](../../code/scripts/build_starry_r2.sh) · [分区与恢复](../whole-ota/README.md) · [原生主题开发](../../code/tools/theme_compiler/AGENT.md)

## 给 Agent 的任务入口

可直接交给 Agent 的任务示例

> 按本指南为 PCB1_2 构建 001 星月夜 R2 离线版。先核对 SDK 提交、板型和配对来源，再从原始资源生成黑白初装与手机 OTA。检查两个接收端、四段资源和 SHA256SUMS。只交付 ready 目录并列出文件用途和未验证项，不刷板、不上传密钥。

先运行 `git status -sb` 和 `python3 code/scripts/theme_catalog.py list`。确认板型、主题编号、目标格式和现有设备的配对来源。只编译时无需连接设备。以下步骤不刷板、不发布、不会搜索或连接蚂蚁保护板和远驱控制器。

| 目标 | 使用的入口 | 可交付文件 |
| --- | --- | --- |
| 001 星月夜 Scene21，黑白初装后用手机升级 | 本文的 R2 脚本 | 同一把本地密钥配套的初装镜像和整机 OTA 包 |
| 用户已经安装 GitHub v5 Public，只需升级 | [下载配套 Public R2](../releases/README.md) | 已发布的 R2 Public BIN。自编译的 Local 包不能替代 |
| 修改 032 富春山居图、040 凯风快晴或其他已登记主题 | 下方的目录工具 | 对应主题的安装器、U2 数据和主程序 |
| 从一幅画新建五页主题 | 下方的原生 C 工程 | 可编辑源码、预览、安装器、U2 数据和主程序 |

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

## 构建星月夜 R2

在同一终端执行，确保 `BK7258_SDK_ROOT` 已设置。首次使用全新目录，脚本自动生成 32 字节的本地配对材料。

```bash
cd "$HOME/BK7258"
unset BK7258_OTA_KEY BK7258_PROTOCOL_DIR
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
| `Basic-v5-R2-Local-0x000000.bin` | 3,133,440 字节，已含引导、分区表、CP、AP 和物理 CRC。仅用于主控串口初装 |
| `StarryNight-v5-R2-Local-OTA.bin` | 手机网页上传，含主程序和四段资源。不要直接烧入主控或 U2 |
| `SHA256SUMS` | 在 ready 中运行 `sha256sum -c SHA256SUMS`。时间戳、密钥和工具链会影响整包摘要 |

脚本先执行基础回归和 U2 素材测试，再从仓库原画和 C 源码重建 [Scene21](../performance/starry-night/scene21.md) 并核对摘要。随后按 basic、starry 的顺序构建并保留各自的 RBL、map 和接收端测试程序。两份基础包必须相同，两份日志都应包含 `device links: OFF` 和 `bms_ble_offline.c.obj`。最终执行故障注入、两次 HTTP 接收模拟和镜像身份检查。只有全部通过才出现 `ready/`。同一 SDK 禁止并发编译。

## 其他主题

先核对编号。下面用 032 举例，普通主题安装器会临时替换主程序，不能作为手机文件上传。不要把这组文件与 R2 分区或多主题试验版混用。

```bash
unset BK7258_PROTOCOL_DIR BK7258_WHOLE_OTA BK7258_U2_ART BK7258_DUAL_PLAYER
unset BK7258_NOR_OUTPUT BK7258_PROJECT_THEME BK7258_THEME_HTTP BK7258_THEME_NATIVE BK7258_THEME_BENCH
export BK7258_PSRAM_MIB=16
python3 code/scripts/theme_catalog.py check 32
python3 code/scripts/theme_catalog.py installer 32
python3 code/scripts/theme_catalog.py app 32
```

核对 `firmware/round66/32/` 下的 `installer.bin`、`u2.bin` 和 `app-offline.bin`。按[五页烧录顺序](../releases/flashing.md#富春与凯风五页版)，先把安装器写到主控 0x0，等 `KF_NOR_VERIFY PASS` 并核对本次构建的 CRC32，再把应用写到主控 0x0。`u2.bin` 用于核对资源，不能当作主程序。新主题先在独立目录生成原生 C 工程，审阅源码后再执行预览和编译。

```bash
python3 -B code/tools/theme_compiler/agent.py init build/river --base 32
python3 -B code/tools/theme_compiler/agent.py preview build/river
python3 -B code/tools/theme_compiler/agent.py build build/river
```

检查 `build/projects/river/` 下的五页预览及构建清单，交付源工程、预览和配套文件。详见[主题接入说明](../../code/tools/theme_compiler/AGENT.md)。

## 验证过的构建路径

使用项目 `3505643` 加本页脚本、上面的 SDK 基线，在独立检出的仓库和 SDK 中验证。以下都是编译与主机验证，本次未刷板。

| 路径 | 本次结果 |
| --- | --- |
| 001 R2 | 从空目录重建 Scene21，四段资源与 R2 Public 逐字节一致。初装镜像 3,133,440 字节，Local OTA 11,379,984 字节。两个接收端的模拟上传、故障注入和 SHA-256 自检通过 |
| 032 五页版 | 滚轮、触摸、长按、设置、姿态和故障状态模拟通过。安装器与离线应用均编译成功，两次生成的 U2 文件完全相同 |
| 其他目录主题与新建工程 | 提供工具入口，须按目标主题单独验收，不能沿用 001 或 032 的结果 |

## R2 验收与故障定位

1. **编译前**记录源码提交、SDK 提交和依赖版本。资源失败先看 `scene.log`，核对原始素材、Node、NumPy 和 Pillow。不要跳过 [Scene21 摘要校验](../../code/tools/theme_compiler/smooth/scene21.json) 或拷贝旧资源凑包。
2. **编译后**查看 `pre.log`、`basic.log` 和 `starry.log`。检查两核链接余量和上面的离线标识。失败时从第一条编译错误排查，保留失败目录，换新输出目录重试。不要交付 `staging`、中间 `basic.bin`、`starry.bin` 或 SDK 的 `app_pack.rbl`。
3. **获得刷板授权后**先备份主控和 U2，按[烧录说明](../releases/flashing.md#星月夜-v5-public)核对所有占用区及下载区首扇区。Local 初装镜像用 BKFIL 写主控 0x000000，不二次加 CRC，不全片擦除。黑白首页进入「主题设置 → 更新主题」，手机连接仪表热点（密码 `12345678`），打开 http://192.168.10.1/ 并用本次六位 PIN 上传同组 Local OTA。全程保持供电。
4. **实机验收**串口 115200，核对 `OTA_APPLY ok=1` 后自动重启，出现 `OTA_GUARD v5-R2`、`U2_ART rc=0`、`KF_NOR rc=0`、`ANIMATION_CHECK`、`TAP_CHECK mismatch=0` 和 `THEME_CHECK ok`，再检查五页导航、切回黑白及重启记忆。网页上传 100% 不代表写入成功。
5. **重复上传**相同资源预期跳过 1828 个 U2 扇区。若出现 `op=unstable`，保留地址、次数和降频日志。等待明确成功或返回维护页后再处理。见[复读保护记录](../ota-u2-retry/README.md)。主题回退只能切回内置黑白，主程序损坏仍需串口恢复。

给用户报告时分开列出源码版本、构建结果、产物与校验值、主机测试、上板结果。没有刷板时注明“未上板”，不能把编译成功当成实机通过。
