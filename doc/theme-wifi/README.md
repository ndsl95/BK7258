# BK7258 手机换主题 · 试验版

本文仅适用于旧版轻量背景。完整主题与内置黑白五页请看 [BKN2 工坊](native.md)。

[主题编译器](../../code/tools/theme_compiler/README.md) · [离线页面源码](../../code/tools/theme_compiler/background.html) · [Scene21 资源基线](../performance/starry-night/scene21.md)

适用 PCB1_2、360 × 360、16 MiB PSRAM、16 MiB 外置 U2，基于 001 五页双核固件。现阶段只更换主仪表背景，沿用原来的指针、字形、布局、告警和其他页面。公开构建沿用离线设备接口，不包含控制器或 BMS 私有协议。已通过主机测试与 SDK 编译，尚未验证实板热点、手机浏览器、SPI 写入、断电和重启。正式使用前核对 U2 分区和原装资源，保留配套应用及资源备份。

## 电脑和手机怎么用

1. 电脑上直接打开 `code/tools/theme_compiler/background.html`。选择 PNG、JPEG 或 WebP，调整缩放、位置和亮度，导出 `.bktheme`。也可导入轻量动画包预览满速档。圆形预览不绘制实时数据，建议车速、读数和指示灯附近保持足够对比度。
2. 安装支持 HTTP 的测试固件后，停车进入 **设置菜单 → 显示设置 → WiFi**。仪表显示本次热点名、随机密码、网址和 6 位确认码。热点限一台手机，约 5 分钟后关闭，长按滚轮可以退出。写入已经开始时请保持供电至完成。
3. 手机连接该热点，选择保持无互联网连接，在浏览器打开 `http://192.168.10.1/`。可直接导入照片，或选择编译好的轻量包。输入确认码，点「上传并应用」。校验写入成功后自动重启。电脑离线页面只提供预览和导出。
4. 「恢复原装星月夜」写入一个恢复标记，再次启用原装资源。原有 U2 基础资源、Scene21 动画和片内资源必须完好。若底层资源受损，网页恢复标记不能修复它们。

## 黑底白字恢复界面

按住滚轮开机，看到 BASIC / RECOVERY 后松开。这个入口在加载 U2 之前检查 P43，使用固件内置字体显示车速、电压、电流，缺失数据用双横线表示。长按滚轮约 0.7 秒后松开可开启热点。正常开机若检测到资源槽损坏且无可用上一版、U2 读取失败、基础素材校验失败或启动画面分配失败，也进入该界面。无可用 U2 时可以查看基础界面，无法写入主题。

## 数据格式和写入边界

- `.bktheme` 在这一版直接使用小端 TAP1。包长最多 524032 字节。静态图有一张 360 × 360 RGB565 停车图、四档各一帧和零个动态图块，共 259224 字节。支持四档动画，设置中的天空笔触关闭时显示停车底图。
- 原装 001 从 U2 的 0x800000 读取 6955944 字节的动画，片内两份配套资源保持原位。轻量槽 A 为 0xF00000 至 0xF7FFFF，B 为 0xF80000 至 0xFFFFFF。各保留 256 字节元数据。该分配仅适用于这套布局。首次写入要求目标槽全为 0xFF，拒绝覆盖未知内容。
- 设备从本地槽表选择非当前槽。上传数据只进入 PSRAM，通过长度、尺寸、档位、图块范围和顺序、TAP1 正文 CRC 校验后才暂停 SPI 预读。登记待写记录，逐页比对回读值，最后写入提交标记。启动时检查记录、全包 CRC 和 TAP1，按序号从新到旧尝试。原装恢复标记的长度为零。主机模拟不能保证物理掉电时扇区擦除的结果，无法识别的残片按未知数据保护。
- 仅在仪表开启热点后提供 HTTP 服务。SDK 的 WiFi 接口转交 CPU0，AP 侧处理网页、校验和外置 Flash。仅支持固定长度的二进制 POST，要求热点地址及本次确认码。服务没有任意地址写入和应用固件升级接口。CRC 用于检错，当前没有主题签名和 HTTPS。
- 全量 Scene21 包超过单槽容量。轻量化保留停车背景，每档均匀取最多 8 帧，优先保留颜色随时间变化较大的图块。未选取的区域保持停车图。轻量包不包含独立精灵、原版双核调度或其他主题的专用布局。

## 构建和验证

从仓库根目录运行，先按 Scene21 文档准备资源与 SDK。编译器默认拒绝超出预算的文件和覆盖已有输出。显式添加 `--compact` 允许简化动效。

~~~sh
python -B code/tools/theme_compiler/wifi_pack.py build/themes/001-starry-night/animation.bin build/starry-lite.bktheme --compact
python -B code/tools/theme_compiler/wifi_pack.py build/themes/032-tap/animation.bin build/fuchun-lite.bktheme --compact
python -B code/tests/theme_compiler.py
bash code/tests/check.sh
node code/tests/theme_web.cjs build/codec-test.bktheme build/starry-lite.bktheme build/fuchun-lite.bktheme

BK7258_THEME=kaifeng_nor BK7258_ROUND_ID=1 BK7258_PSRAM_MIB=16 \
BK7258_DUAL_PLAYER=1 BK7258_THEME_HTTP=1 BK7258_FIRMWARE_OUTPUT="$PWD/build/theme-http.bin" \
bash code/scripts/build.sh wb5e_lvgl_pcb1_2_bms_nor
~~~

省略 `BK7258_THEME_HTTP` 得到不启动主题服务、不读取轻量槽的原版构建。两个版本沿用原有 Flash 分区。HTTP 版本的 AP 代码区余量很小，加入私有模块前需要重新核对链接映射。应用镜像不包含外置和片内的配套资源。

主机测试用模拟收发及 NOR 执行固件处理函数，覆盖拆包、确认码、来源、长度、损坏文件、未知数据保护、写入中断、标记失败、重启选槽和恢复。上板时先确认原版和按键恢复入口，再测手机上传、回读、重启、第二次更新和恢复原版。未验证前请勿将该镜像作为正式车用固件。
