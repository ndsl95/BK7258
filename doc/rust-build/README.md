# BK7258 固件优化与 Rust 双协议构建指南

**凡需连接蚂蚁 BMS 或远驱控制器的仪表固件，使用低栈高速 Rust 静态库。每种协议只链接一份实现。无法证明最终应用使用 Rust 时，停止交付并说明缺少的依赖，不得改用 C 解析器、离线桩或旧固件。**

这条规则适用于新主题、普通应用、串口安装和 Wi-Fi 整机 OTA。只需预览界面或明确要求公开离线版时，使用离线构建，并标明不支持真实设备通信。安装器和资源桥无需运行仪表协议。

## 先确认工作树

公开仓库提供[构建校验脚本](../../code/scripts/device_links.py)，私有库、适配代码和生成器由受信任的外部目录提供。旧分支可能仍注入 C 解析器或清空协议配置。仅设置环境变量或看到 `device links: ON` 不能证明 Rust 已链接。下列命令用于受信任的工作树。切换分支、复制工程或更换电脑后重新核对。

1. 在仓库根目录检查 `git status -sb` 和目标板型。确认本次需要设备通信还是公开离线。延续原有私有固件时保留设备通信。
2. 私有构建先设置 `export BK7258_REQUIRE_RUST=1`，再运行下方预检。此模式下，缺少配置或显式选择离线都会报错。`BK7258_PROTOCOL_DIR` 非空时优先使用该目录。变量未设置时才读取当前工作树根目录的 `.bk7258-protocol-dir`，文件只写一行受信任的 Linux 或 WSL 绝对路径。公开离线版请在单独终端设置 `export BK7258_REQUIRE_RUST=0 BK7258_PROTOCOL_DIR=""`，避免继承私有配置。未启用强制模式且没有任何配置时默认离线。
3. 检查实际打包入口是否保留该选择，特别是 R2、主题构建器及其启动的子进程。发现旧 C 注入或清除配置时，换用已集成的工作树。不要从旧版 SDK 手工复制对象文件。

```bash
# 私有构建预检。在仓库根目录使用 Bash，后续构建沿用当前终端。
export BK7258_REQUIRE_RUST=1
(
  set -eu
  test -f code/scripts/device_links.py
  grep -Fq 'rust/build.py' code/scripts/build.sh
  grep -Fq 'device_links.py" verify' code/scripts/build.sh
  if test -f code/scripts/build_starry_r2.sh; then
    grep -Fq 'device_links.py resolve' code/scripts/build_starry_r2.sh
    if grep -Eq '^[[:space:]]*unset .*BK7258_PROTOCOL_DIR' code/scripts/build_starry_r2.sh; then exit 1; fi
  fi
  provider=$(python3 code/scripts/device_links.py resolve)
  test -n "$provider" && test -f "$provider/rust/build.py" || exit 1
  echo 'Rust provider ready'
)
```

只有退出码为 0 才继续。预检只确认入口和依赖，构建会执行提供目录中的脚本。只执行可信的提供程序。不要把私有路径写进仓库。

## 编译和验收

- 先跑 `bash code/tests/check.sh`。按[主题固件编译指南](../theme-firmware/README.md)选择入口，同一 SDK 串行构建，公开和私有输出分目录。使用支持 `thumbv8m.main-none-eabihf` 的工具链，由统一构建生成 `libdashboard_rust.a`，经 C ABI 接入 AP。
- 交付前核对本次应用的 `app.elf`、`app.map` 和 `armino/ap/libap.a`。使用本轮 SDK 中的 AP 构建目录，不能拿另一个主题或上次构建的检查结果代替。

```bash
# 将 AP_BUILD 指向本次仪表应用的 bk7258_ap 目录。
python3 code/scripts/device_links.py verify "${AP_BUILD:?请设置本轮 AP 构建目录}" ON
```

| 目标 | 验收条件 |
|---|---|
| 私有双协议版 | 校验退出码为 0，出现 `verified device backend: rust-low-stack`。每个协议入口仅定义一次，链接映射指向 `libdashboard_rust.a(rust_single.o)`。允许 C 蓝牙适配层，禁止同时出现 `ant_status.c.obj`、`fardriver.c.obj` 或离线桩 |
| 公开离线版 | 先关闭强制模式并显式选择离线，校验参数改为 `OFF`，确认 `verified device backend: offline`，检查仅使用离线桩，无私有库或绑定实现 |
| 串口包和 OTA | 先验证目标应用，再从同一轮产物生成安装包和 OTA，核对板型、配对来源、U2 资源和校验清单。重新封装旧 RBL 不会改变协议实现 |

交付记录注明构建基线、目标、后端校验结果和实机验证范围。不得公开提供程序、协议细节、绑定实现、密钥、设备标识、私有固件或本机配置。实机扫描成功只证明扫描路径工作，真实通信还要验证连接、数据更新和断线重连。

## 优化边界与实测依据

| 模块 | 采用方案 | 验证重点 |
|---|---|---|
| 蚂蚁 BMS、远驱控制器 | Rust 低栈高速版，负责报文解析、损坏报文恢复和协议命令处理 | 正常帧、分片、粘包、损坏后恢复、栈峰值和最终链接体积 |
| 蓝牙、绑定、车辆数据模型、业务及界面 | 保留 C，协议调用走统一接口 | 切页、传感器、有效性和设备状态。其他协议单独评估 |
| 星月夜 001 渲染 | C RGB565 快速插值、天空自适应预解码、DMA2D 圆屏分带 | 保留生产帧的预解码范围和圆屏边缘余量，检查像素一致性、DMA 同步和前后台帧率 |

[双协议实板回放](../../README.md)中，每批平均解析耗时从 288.90 μs 降至 71.23 μs，任务栈峰值从 688 B 降至 584 B。约 4.06 倍的提速仅指这批协议解析。

星月夜三项渲染优化另做同板各 10 分钟对照，两组均使用 Rust 双协议。AP1 从 92.48% 降至 91.28%，AP0 从 60.93% 升至 62.50%，双核平均从 76.70% 升至 76.89%。前景发屏均约 60 Hz，背景交接从 59.43 提至 59.93 次/秒，后台超过 16.67 ms 的占比从 30.05% 降至 17.00%。这些是渲染改动的单轮实测，超预算比例不能直接换算为屏幕掉帧率。
