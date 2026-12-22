# BK7258 仪表开发

[主题固件编译指南](../doc/theme-firmware/README.md) · [星月夜 R2 一键构建](scripts/build_starry_r2.sh)

[星月夜 U2 OTA 重试](../doc/ota-u2-retry/README.md) · [星月夜 U2 素材可选构建](../doc/starry-u2-art/README.md) · [星月夜 v5 整机 OTA 构建和测试](../doc/whole-ota/README.md#构建与验收) · [接收服务和启动自检](projects/wb5e_lvgl/ap/whole_ota/) · [打包脚本](scripts/whole_ota.py)

[星月夜 Scene21 基准、构建和回归](../doc/performance/starry-night/scene21.md) · [十步优化摘要](../README.md#星月夜十步优化) · [原生主题工坊](tools/theme_compiler/README.md) · [Agent 接入](tools/theme_compiler/AGENT.md) · [WiFi 资源切换](../doc/theme-wifi/native.md)

从仓库根目录执行下面的命令。先看 [硬件与构建依赖](../doc/releases/flashing.md)，准备独立的 Beken SDK 工作目录。原有 `build.sh` 入口继续支持早期工程。

[双核渲染实验与验证步骤](../doc/performance/starry-night/reproduction.md) · [固件开发技能索引](../doc/skills/README.md)

## 选一套主题

[主题目录工具](scripts/theme_catalog.py)覆盖 PCB1_2 外置 NOR 工程的 69 套主题。01、32、40 用五页导航，43–108 沿用八页。其他画廊作品保留原流程。编号在命令行可写成 001 或 1。

```bash
python3 code/scripts/theme_catalog.py list
bash code/tests/check.sh
```

第一条列出编号、页数、名称与资源位置。第二条依赖 Bash、Python 3、Pillow 和支持 C11 的 cc，验证目录、动效、静止状态、原图只读和文字保护区域。

安装 SDK 编译依赖、主机 GCC 和 Pillow 后，可以单独模拟、编译主程序或编译资源安装器。下列命令都不连接设备。SDK 构建会同步工作目录并修改补丁，同一 SDK 内按顺序运行。

```bash
export BK7258_SDK_ROOT=/path/to/bk7258
export BK7258_PSRAM_MIB=16  # 按实物选择 8 或 16，与外部 Flash 容量分开
unset BK7258_PROTOCOL_DIR  # 使用本地配置，私有版设 BK7258_REQUIRE_RUST=1，公开版显式 export BK7258_REQUIRE_RUST=0 BK7258_PROTOCOL_DIR=""
python3 code/scripts/theme_catalog.py check 1
python3 code/scripts/theme_catalog.py app 1
python3 code/scripts/theme_catalog.py installer 1
```

- `python3 code/scripts/theme_catalog.py build 32` 自动生成 `build/delivery/32/Serial-Install.zip`、`WiFi-OTA.bin` 和校验清单。仅适用于 16 MiB PSRAM 的 PCB1_2。自定义工程和 COM 口安装见[编译指南](../doc/theme-firmware/README.md)。
- `check` 在临时目录运行 LVGL 主机测试，保留已有画廊图片。星月夜可指定 `STARRY_RGB565=/tmp/home.raw` 导出 60 帧 360 × 360 RGB565 首页模拟画面，输出文件会覆盖同名文件。
- `app` 按[设备协议构建规则](../doc/rust-build/README.md)生成 `app-linked.bin`（私有 Rust 双协议）或 `app-offline.bin`（公开离线演示）。
- `installer` 生成独立的 `installer.bin`，与应用配套的资源为同目录的 `u2.bin`。不要拼接两个主控镜像。刷写前核对硬件和资源版本，已核实 U2 一致时复用现有资源。

### PSRAM 时钟

PCB1_2 的 16 MiB kaifeng_nor 仪表应用默认选择 160 MHz。可在构建前设置 `BK7258_PSRAM_MHZ=120` 回到 SDK 默认档位。8 MiB 目标、其他工程和资源安装器保持原配置。此选项不改变外置 SPI NOR 的时钟或分区。星月夜双核播放器的背景目标默认 60 FPS，保留前景超时保护。

CP 在芯片检测结束后通过链接器包装 psram_hal_set_default_clk，再调用 SDK 的 bk_psram_set_clk。SDK 源码不需要改动。构建脚本核对 CP ELF 中的包装符号，不能据此推断板上稳定性或刷新率。比较性能时使用相同的资源、模拟输入和统计开关，并在记录中标明频率。

## 代码从哪里读

[AP 工程](projects/wb5e_lvgl/ap/)负责界面，CP 工程保留平台与通信核初始化。公共逻辑只读设备接口，主题绘制只消费显示数据。

| 任务 | 入口 | 责任边界 |
| --- | --- | --- |
| 启动、屏幕与输入 | [ap_main.c](projects/wb5e_lvgl/ap/ap_main.c) | 主循环、屏幕、滚轮与触摸调度 |
| 数据与偏好 | [dashboard_model.c](projects/wb5e_lvgl/ap/dashboard_model.c)、[display_pref.c](projects/wb5e_lvgl/ap/display_pref.c) | 数据状态与持久化，不在动效中做协议解析 |
| 设备后端 | [bms_ble.h](projects/wb5e_lvgl/ap/bms_ble.h)、[离线实现](projects/wb5e_lvgl/ap/bms_ble_offline.c) | 控制器和 BMS 协议实现留在外部目录 |
| 选择编译源 | [cmake/sources.cmake](projects/wb5e_lvgl/ap/cmake/sources.cmake) | 按板型、后端、资源方式及主题选择源文件 |
| 公共绘制 | [graphics/rgb565.h](projects/wb5e_lvgl/ap/graphics/rgb565.h)、[kaifeng.c](projects/wb5e_lvgl/ap/kaifeng.c) | 像素混合、LVGL 生命周期及遗留渲染适配 |
| 首页与导航 | [round66.h](projects/wb5e_lvgl/ap/round66.h)、[五页界面](projects/wb5e_lvgl/ap/ui/five_page/) | 数据格式、页面顺序、返回路径及字体 |
| 主题细节 | [星月夜](projects/wb5e_lvgl/ap/themes/001-starry-night/)、[富春和凯风](projects/wb5e_lvgl/ap/themes/landscape/) | 专属笔触、光照、刻度和局部读数 |
| 资源与预览 | [原图和布局](../doc/round66/assets/)、[打包器](scripts/pack_round66.py)、[主机测试](../doc/round66/host.sh) | 资源按编号保存，模拟与实板使用同一套绘制代码 |

## 增加或调整主题

1. 先检查原画和 [主题设计技能](../doc/skills/round-dashboard-ui/SKILL.md)。改已有主题保留编号。增加外置主题时在目录工具登记编号，核对布局元数据、资源打包规则、目标页数和编译条件。
2. 把独有动效放在主题目录。优先使用可单独编译的 C 文件，显式传入帧缓冲、只读底图、强度和相位。共享滚轮行为放在界面层。添加新源文件时同时接入主机和固件构建。
3. 检查静止、断连、最高速、正负电流与五页循环。修改公共层时至少复测 1、32、40、43。对比同一输入的原始帧，检查资源校验、双核内存布局和实际链接的后端。
4. 对外提交前按[维护速查表](../doc/agents/README.md)检查范围。私有协议、本机配置、SDK 和构建产物留在仓库外或忽略目录。

当前先分离星月夜和公共五页逻辑。八页主题仍共用 `round66_motion.h`，富春和凯风仍共用山水动效，旧工程的目录名与构建参数保持兼容。
