# 星月夜 v5 · 主题设置与整机 OTA

[返回首页](../../README.md#wi-fi-更新) · [安装说明](../releases/flashing.md#星月夜-v5-public) · [公开版校验清单](../../releases/StarryNight/20261220-ota-v5-r2/SHA256SUMS)

本文描述已发布的星月夜。新版[自编译工具](../theme-firmware/README.md)另支持仅带基础图和主程序的 BK21OTA6，不能上传到已发布的 Public 接收端。

**v5 R2 Public 公开离线版**包含黑白初装 ZIP 和星月夜手机 OTA BIN。它们使用独立的配对材料，不含私有蓝牙协议，不能与自编译版或实测板混用。公开版通过了离线编译、HTTP 分片上传、错误 PIN、破损包、写入中断及重试、模拟回读和回退测试。四段资源与实测包逐字节一致，公开版完整安装仍待上板复测。共享配对材料随固件分发，不能用作生产环境的签名信任根。仅在受控环境使用可信来源的附件。

R2 两份公开固件均启用[星月夜静态资源压缩](../starry-u2-art/README.md)和[擦除前复读保护](../ota-u2-retry/README.md)。[R2 实机排查](../ota-spi-dma/README.md)使用配对测试版。原版 v5 Public 沿用相同分区与公开测试配对材料，旧接收端已通过 R2 包的主机上传测试。

## v5 分区与启动图解

[主控和 U2 地址图](flash-map.svg) · [写入与提交图](install-flow.svg) · [开机与回退图](boot-flow.svg) · [按现象排查](../../README.md#启动失败怎么办) · [自检错误码](#自检错误码)

### 手机包内的顺序与写入顺序

[Public v5 R2 发布包](../../releases/StarryNight/20261220-ota-v5-r2/SHA256SUMS)共 **11,379,968 字节**。下表按文件顺序排列。接收后先校验，再写程序主体和四段资源，最后提交程序首扇区。文件偏移从 0 起算，不能当作烧录地址。

| 文件偏移（字节） | 内容 | 长度（字节） | 去向 |
| ---: | --- | ---: | --- |
| 0 | BK21OTA5 包头 | 80 | 接收端验证版本、总长、程序长度和包头 HMAC，核对载荷 SHA-256 |
| 80 | 基础图 | 526,880 | U2 `0x600000` |
| 526,960 | TAP1 动画 | 6,955,944 | U2 `0x800000` |
| 7,482,904 | 天空笔触 smooth.bin | 1,839,568 | 主控 `0x510000` |
| 9,322,472 | 表盘 planes.bin | 539,976 | 主控 `0x6D2000` |
| 9,862,448 | CP + AP 的 app_pack.rbl | 1,517,520 | 主控 `0x2FD000` 暂存，重启后由引导程序处理 |

主控 `usr_config` 位于 `0x4FD000–0x50BFFF`。其中 `0x4FD000` 和 `0x4FE000` 各占一个 4 KiB 扇区，交替记录主题选择、安装标记和一次性 Wi-Fi 请求。新记录写入另一扇区并回读，开机从校验有效的记录中取最新一条。若两条都无效，默认进入黑白主题。这两条记录只保护选择信息，无法恢复被覆盖的动画。

主控 `0x50C000–0x50FFFF` 与 `0x756000–0x7F9FFF` 在本版分区表中未分配。末端的 `0x7FA000`、`0x7FC000`、`0x7FE000`、`0x7FF000` 分别是 easyflash、easyflash_ap、sys_rf、sys_net 的起点。迁移前保留本板数据。

### 如何判断更新到了哪一步

| 串口信号 | 已经确认的状态 | 下一步 |
| --- | --- | --- |
| `OTA_LAYOUT 2fd000 200000` | 读到了下载区起点与长度，数值为十六进制 | 还要核对场景分区起点 `0x510000`、长度 `0x246000`。不匹配时服务不开放 |
| `OTA_HTTP_READY port=80` | 维护网页开始监听 | 手机上传配套包 |
| `OTA_APPLY ok=0` | 本次安装失败，单凭这一行不能确定出错阶段 | 记录最后阶段，确认写入停止后再重试。包头或 PIN 被提前拒绝时可能没有这行日志 |
| `OTA_APPLY ok=1` | 程序与资源已提交 | 等待重启，检查主题记录与首帧 |
| `THEME_BOOT basic=0 installed=1 wifi=0` | 当前选择星月夜，非维护模式 | 等待 `THEME_CHECK ok` 或失败编号 |
| `THEME_FALLBACK BASIC` | 已保存并回读黑白记录，即将重启 | 重启后确认 `basic=1 installed=0 wifi=0`。检查故障原因后重传 |
| `THEME_FALLBACK save failed, reboot suppressed` | 三次保存均未成功，已停止主动重启 | 检查供电、配置扇区及写保护状态。保留本板原始备份 |

### 自检错误码

在串口搜索 `THEME_CHECK failed=N`。下表对应 [health.h](../../code/projects/wb5e_lvgl/ap/whole_ota/health.h) 和 [加载流程](../../code/projects/wb5e_lvgl/ap/theme_engine/prefetch.inc)。编号表示检测失败的环节，不能单凭编号判定硬件损坏。

| N | 环节 | 优先检查 |
| --- | --- | --- |
| 3 / 4 | 启动画面 / 基础图 | 启动资源、U2 基础图及读取日志 |
| 5 / 6 / 7 | 互斥锁 / 线程 / 内存池 | 任务创建日志和可用内存，核对 16 MiB PSRAM |
| 8 / 9 / 10 | 外置 NOR / 动画头 / 动画块 | U2 识别、TAP1 格式和数据读取重试 |
| 11 / 12 | 天空笔触 / 表盘 | 主控 `0x510000` / `0x6D2000` 两段数据是否与程序配套 |
| 13 / 14 | 动画任务 / 首帧像素 | 双核任务能否启动、`TAP_CHECK` 的差异值 |
| 15 | 启动加载超时 | 60 秒时仍处于 `TH_LOADING`。已加载、只等待返回首页比对的情况不触发此超时 |

实现入口包括[打包与分区](../../code/scripts/whole_ota.py)、[写入与提交](../../code/projects/wb5e_lvgl/ap/whole_ota/install.h)、[主题选择](../../code/projects/wb5e_lvgl/ap/whole_ota/choice.inc)和[回退逻辑](../../code/projects/wb5e_lvgl/ap/whole_ota/health.inc)。

## 2026-12-20 单板验证

以下数据来自一台 PCB1_2 的配对测试版。v4 验证了主题选择，v5 验证了启动自检和故障回退。

| 测试 | 串口观察 |
| --- | --- |
| v4 双向切换 | 03:03:29 黑白首页，03:03:46 星月夜，安装标记保留。断电约 15 秒后仍进入星月夜。黑白主题已验证重启记忆，未单独确认断电冷启动 |
| v5 手机更新 | 03:44:38 开始校验，03:45:16 提交成功，03:45:50 启动星月夜，03:45:56 自检通过。动画 6,955,944 字节，读取重试 0 次，首帧差异 0，自检 6,008 ms |
| v5 实机故障 | 备份后仅翻转主控 Flash 中 `smooth.bin` 的一位。U2 动画校验通过，天空笔触校验报 `THEME_CHECK failed=11`。设备保存黑白选择并自动重启，记录 `THEME_FALLBACK BASIC` 和 `basic=1 installed=0 wifi=0` |
| 恢复验证 | 串口恢复天空数据后重启仍为黑白。恢复原主题记录后重新进入星月夜，回读的 1,921,024 字节与备份完全一致，自检 6,002 ms，动画预读完成 |

故障注入只改动了主控中的天空动画。U2 损坏、超时及写入错误通过主机模拟验证。实测板已有配套 U2 数据，上传会跳过相同扇区。未验证空白 U2、升级中断电或实车连接。

<details>
<summary>早期 v2 分区故障记录</summary>


> **暂停使用 v2 手机包。** 2026-12-20 实测，第一次在 Program 阶段返回等待，串口记录 `OTA_APPLY ok=0`，具体原因未定位。第二次记录 `OTA_APPLY ok=1` 并进入星月夜首页，但重启后出现 `DETAIL_FAIL smooth` 和 `DUAL_ALLOC_FAIL`。串口读回主控 Flash 的 0x420000–0x665FFF，整段均为 0xFF。包内这两段资源与原板备份一致。仅从原板备份补写这两段后，启动出现 `DETAIL_READY`、`RIM_READY`、`DUAL_WORKER` 和 `TAP_CHECK mismatch=0`。此次整机 OTA 未通过验收。以下保留 v3 实测记录，当前手机包使用 v5。

</details>

## v5 星月夜启动自检

未公开的实测配套包为 `StarryNight-Scene21-WiFi-OTA-v5.bin`，11,470,208 字节。SHA-256 为 `afcdb37635a65dc3a0ea5fe678d9f047ce2c369bb460042a898acc17258189f6`。初装 basic v5 后进入黑白首页，通过「主题设置 → 更新主题 → 开启 WiFi」上传。v4 包与 v5 不互通。下方历史实测仅对应各自版本。

每次启动星月夜都检查基础图、天空笔触、表盘数据和 U2 全部 3,397 个动画块。仪表先显示首页，待后台校验、双核动画任务启动和首帧像素比对完成，串口输出 `THEME_CHECK ok`。如果用户在首页比对前翻页，回到首页时再比对。动画预读完成另见 `ANCHORS_READY`。

- 每个动画块最多读取六次，重试时逐级降频。启动加载超过 60 秒，或检测到资源、内存、解码任务创建及首帧比对失败时，输出 `THEME_CHECK failed`。失败编号对应 [health.h](../../code/projects/wb5e_lvgl/ap/whole_ota/health.h)。
- 回退会把主题设置改为黑白并清除星月夜可选标记，回读成功后记录 `THEME_FALLBACK BASIC` 并重启。请重新上传配套包。设置保存共尝试三次仍失败时不主动重启，避免反复启动。黑白主题和 WiFi 维护模式不触发该自检。
- 该保护依赖主程序可以执行、Flash 可写和系统调度正常。无法替代主程序损坏时的串口恢复。正常运行时后续偶发的预读错误不触发自动重启。

## v3 单板实测（2026-12-20）

已在同一台 PCB1_2 上完成一次 Ocean v3 → 星月夜 v3 手机 WiFi 升级。首次分区迁移使用串口，随后由手机上传，重启后未再用串口补写。测试包 `StarryNight-Scene21-WiFi-OTA-v3.bin`，11,450,528 字节，SHA-256 为 `d152b925b1578b0b7c2f278b243fbcdd979c56c752ad9589c6e8ec36d72b78d9`。仅供本机配对测试。

| 串口时间 | 结果 |
| --- | --- |
| 02:28:18 | 校验文件，开始 Program |
| 02:28:49 / 02:29:01 | Animation / Sky and dial |
| 02:29:58 | Commit，`OTA_APPLY ok=1` |
| 02:30:32–34 | `OTA_STAR_READY v3`，星月夜首帧，`DETAIL_READY smooth=1`，`RIM_READY planes=2069`，`DUAL_WORKER cpu=2`，`TAP_CHECK mismatch=0` |

本次验证覆盖重启后资源加载。U2 原有相同内容会跳过写入，尚未验证全新空白 U2、掉电恢复或其他主题。

## v4 默认主题与手机更新

- 黑白初装版 basic 上电使用内置表盘和字体。与星月夜共享主仪表、电芯详情、车辆状态、驻车状态、设置菜单，沿用相同的滚轮与触摸导航。黑白模式隐藏专用动画选项。
- 进入「设置菜单 → 主题设置 → 选择主题」。初装时第二项显示「未安装」。成功更新后，勾选标出当前主题，选择另一项后确认「立即重启」。选择默认主题会保留已安装的星月夜。
- 进入「主题设置 → 更新主题」，停车后选择「开启 WiFi」。仪表重启到一次性维护模式，暂时停止控制器和 BMS 连接。未开始上传时按住滚轮退出，重启后恢复正常连接流程。若已绑定控制器且缺少有效静止数据，菜单会拦截重启。按住滚轮上电仍可进入维护模式。
- 本机测试包为 StarryNight-Scene21-WiFi-OTA-v4.bin，11,469,792 字节，SHA-256 为 `76d72a111445fcd244b6c03e554105d1dcfce598edc0ede1c608a944f6579503`。包内同时包含程序与资源。仅支持一套配套的星月夜，旧包及任意主题包均不兼容。主程序损坏时仍需串口恢复。
- 主题选择、安装状态和一次性维护请求轮流保存到 usr_config 的 0x4FD000 与 0x4FE000。迁移前应确认这两个扇区可用。这台板上的原内容已核对为备份中的旧动画数据。

## 手机试用

适用于已串口安装匹配分区表及 basic v5 Public 的 PCB1_2。要求 8 MiB 主控 Flash、16 MiB PSRAM 和 16 MiB U2。原星月夜五页 ZIP、独立回读 ZIP、SDK RBL 和多主题 .bktheme 都不能直接上传。公开版只选 `StarryNight-Scene21-WiFi-OTA-v5-R2-Public.bin`。自行构建时应另生成配对密钥，初装与 OTA 构建必须配套。

1. 停车，保持稳定供电。先把 BIN 下载到手机本地文件夹，再连接屏幕显示的 BK7258 热点，Wi-Fi 密码为 `12345678`。手机提示无互联网时选择保持连接。
2. 手动打开 http://192.168.10.1/ ，选择文件，输入屏幕上的六位 PIN，点击“上传并更新”。网页使用屏幕上的随机六位 PIN，与固定热点密码不同。无需互联网。
3. 等待仪表校验、写入并重启，期间不要断电。上传到 100% 只表示传输完成。看到星月夜首页后检查翻页、天空笔触、动画倍率及断电记忆。
4. 黑白初装版通过主题设置进入维护界面。星月夜 OTA 版正常开机进入仪表，按住滚轮上电直到显示维护界面可再次上传。原有无 OTA 版本需要先通过串口安装匹配分区表。

## 分区和恢复

仅在独立构建选项 BK7258_WHOLE_OTA 为 basic、ocean 或 starry 时启用。首次安装需备份整片 Flash，核对板型、启动区、U2 内容及原有测试区。维护模式独占资源总线，不并行启动动画。旧 OTA 暂存区不足，首次串口安装重新生成启动分区表。程序升级采用 SDK 的 CP + AP app_pack.rbl，不从网页更新引导程序。此版只支持固定尺寸的星月夜资源。

| 芯片 | 偏移 | 用途 |
| --- | --- | --- |
| 主控 | 0x000000 / 0x011000 / 0x165000 | 引导、CP、AP |
| 主控 | 0x2FD000–0x4FCFFF | OTA 下载区 2048 KiB，限制 RBL 至 1920 KiB |
| 主控 | 0x4FD000–0x50BFFF | usr_config，迁移前确认旧区为空或单独迁移 |
| 主控 | 0x510000 / 0x6D2000 | scene 分区，存储 smooth.bin、planes.bin，结束于 0x755FFF |
| 主控 | 0x7FA000 起 | 保留设置、校准和网络配置 |
| U2 | 0x600000 / 0x800000 | 基础图、TAP1 动画 |

v5 使用 BK21OTA5 包头，拒绝旧包。仅更新手机包无法改变引导分区表。请先备份并核对原板分区，保留配置和校准数据。普通非 OTA 版继续使用原资源地址。

程序先在内存中校验包头 HMAC-SHA256 和全部载荷 SHA-256，再清空下载首扇区，写入程序主体，比较两颗 Flash 的四个资源区，分扇区写入变化并回读，最后提交 RBL 头并重启。更新期间不要拔电。单槽资源没有断电自动回滚，若写入中断且维护模式可用，请重传配套包。无法启动时通过串口恢复原板程序、分区表和对应主控资源，必要时还原配套 U2；不要把别的设备的设置、网络或校准数据刷入本板。

## 构建与验收

首次构建请先看[主题固件编译指南](../theme-firmware/README.md)。一键脚本生成已补齐物理长度的黑白初装镜像和可上传的手机 BIN。下方为分步调试命令，原始 basic.bin 是中间文件。

使用仓库的 [Scene21 资源编译步骤](../performance/starry-night/scene21.md) 和独立 SDK 工作区。在仓库外保管 32 字节随机密钥，接收端和打包端必须配对。使用环境变量传入绝对路径，不要把密钥、含密钥的 SDK 目录或调试日志纳入仓库。此实验版使用共享密钥，不能作为公开发行签名体系，尚无防降级或断电双槽恢复。

```bash
export BK7258_U2_ART=1
unset BK7258_PROTOCOL_DIR  # 读取本地协议配置。私有版设 BK7258_REQUIRE_RUST=1，公开版显式 export BK7258_REQUIRE_RUST=0 BK7258_PROTOCOL_DIR=""
export BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 BK7258_DUAL_PLAYER=1
export BK7258_SCENE_DIR="$SCENE" BK7258_OTA_KEY="$KEY" BK7258_NOR_OUTPUT="$OUT/base.bin"
export BK7258_SDK_ROOT="$SDK"
project=wb5e_lvgl_pcb1_2_bms_nor
for mode in basic starry; do
    BK7258_WHOLE_OTA="$mode" BK7258_FIRMWARE_OUTPUT="$OUT/$mode.bin" bash code/scripts/build.sh "$project" || exit 1
    cp "$SDK/build/bk7258/$project/package/app_pack.rbl" "$OUT/$mode.rbl" || exit 1
done
python3 code/scripts/whole_ota.py pack "$OUT/StarryNight-Scene21-OTA.bin" "$KEY" "$SCENE" "$OUT/base.bin" "$OUT/starry.rbl"
cc -std=c11 -O2 -Wno-deprecated-declarations -Icode/projects/wb5e_lvgl/ap code/tests/whole_ota.c -lcrypto -o "$OUT/check-ota"
"$OUT/check-ota" "$KEY" "$OUT/StarryNight-Scene21-OTA.bin"
cc -std=gnu11 -O2 -Wno-deprecated-declarations -Icode/projects/wb5e_lvgl/ap -I"$SDK/projects/$project/ap" code/tests/whole_http.c -lcrypto -o "$OUT/check-http"
"$OUT/check-http" "$OUT/StarryNight-Scene21-OTA.bin"
```

主机检查覆盖 HTTP 页面、分片上传、错误 PIN、错误来源、破损和截断、模拟写入中断与重试。实际验收需确认 OTA_APPLY ok=1、重启后的 OTA_THEME_READY v5 basic=0、THEME_CHECK ok、KF_NOR、DETAIL_READY、RIM_READY 和 TAP_CHECK mismatch=0，再验证用户操作。仅见 OTA_HTTP_READY 只能证明服务监听成功。
