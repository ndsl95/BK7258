# BK7258 仓库入口

先在仓库根目录运行 `git status -sb`，核对分支和已有改动。按[目录与提交速查表](doc/agents/README.md)定位任务，只看相关行和当前差异。

- 首次接手先看[项目首页](README.md#开发资料)和[代码目录与测试](code/README.md)。按[技能索引](doc/skills/README.md)选择界面、资源编译、渲染、性能或固件架构技能。
- 新建、重建、烧录或打包 OTA 前先读[Rust 双协议构建与验收](doc/rust-build/README.md)。需要 BMS 或远驱通信时先设置 `export BK7258_REQUIRE_RUST=1`，只用低栈高速 Rust 静态库。缺少构建入口、私有依赖或最终链接证明时停止交付，禁止回退到 C 或离线版。
- 编译可安装的主题固件先读[主题固件编译指南](doc/theme-firmware/README.md)。目录主题用 `theme_catalog.py build 编号`，自定义工程用 `agent.py build 工程目录`。独立 SDK 串行编译，核对配对来源，交付串口 ZIP、Wi-Fi BIN 和校验清单。
- 新建主题走 [原生 C 工程](themes/README.md) 与 [Agent 接入](code/tools/theme_compiler/AGENT.md)。用 agent.py init、preview、build。手调参考为 doc/round66/assets/32 和 40，001 是 Scene21 性能基准。
- 改主题先用 `python3 code/scripts/theme_catalog.py list` 核对编号、页数和路径。单套主题放在[主题目录](code/projects/wb5e_lvgl/ap/themes/)，共享导航看[五页界面](code/projects/wb5e_lvgl/ap/ui/five_page/)，缓冲与调度看[公共渲染引擎](code/projects/wb5e_lvgl/ap/theme_engine/)。
- 星月夜 001 先看 [Scene21 优化总结](doc/performance/starry-night/scene21.md#本轮优化总结)，本轮默认测速用 `tap 78`，早期对照看标签 `scene21-baseline`。区分主干源码、实测固件和[已发布安装包](doc/releases/README.md)。复算现有日志无需刷板，分别报告前景发屏与背景交接频率。
- 固件改动先跑 `bash code/tests/check.sh`。修改[资源编译器](code/tools/theme_compiler/README.md)时再跑 `python3 code/tests/theme_compiler.py`。重建资源选空输出目录，同一 SDK 的构建串行执行。
- 保留他人的修改，只暂存本次任务文件。提交前用 `git diff --cached --check` 和 `git diff --cached --stat` 复核。控制器和 BMS 私有协议、绑定实现、本地网络配置及构建产物不进仓库。
- 新任务文档放在 `doc/<任务名>/`。封存前保持源码、模型及构建依赖的资源路径不变。修改 PCB 需要用户明确授权。
- 提交前按速查表同步受影响的首页、图解或版本记录。提交后用实际差异复核。若有遗漏，补充提交并重新检查。
- 目录或维护流程变化时，同步更新速查表。这里仅保留入口。
