# BK7258 目录与提交速查表

[星月夜 Scene21 基准、构建和回归](../performance/starry-night/scene21.md) · [十步优化摘要](../../README.md#星月夜十步优化)

路径从仓库根目录算起。先看本次任务对应的行，再打开相关文件核对。**同一项变更涉及的说明、图片和代码尽量一起提交。** 纯内部调整且用户可见行为不变时，无需重写首页。

## 展示图片导出

- 新主题用 [Agent 预览](../../code/tools/theme_compiler/AGENT.md)。公开图片和动画从无水印原件生成，沿用 [© ndsl95 水印与检查流程](../showcase/README.md#预览水印)。保留原始帧和固件资源，拼图不要重复加印。

## 固件开发入口

- [主题固件编译指南](../theme-firmware/README.md)涵盖[成对打包](../../code/scripts/theme_delivery.py)、[串口安装](../../code/tools/serial_install/)与 Wi-Fi 更新。使用 [serial_delivery.py](../../code/tests/serial_delivery.py) 模拟安装，实机结果另记。
- [星月夜 U2 OTA 重试](../ota-u2-retry/README.md) · [星月夜 U2 素材](../starry-u2-art/README.md)仅在 v5 双核版显式开启 `BK7258_U2_ART=1`。更改字体或基础包时运行 `python3 code/tests/u2_art.py`，程序与基础包须来自同一次构建。
- [星月夜整机 OTA](../whole-ota/README.md) 使用 `BK7258_WHOLE_OTA=basic` 或 `starry`，配套构建和发布。黑白初装和星月夜 OTA 均只发布离线版，保留设备页面，不发布连接和绑定实现。发布前核对两个构建均为 `device links: OFF` 且使用 `bms_ble_offline.c.obj`，配对材料与实测设备隔离。检查 `ap/whole_ota/`、`code/scripts/whole_ota.py` 和 `code/tests/whole_*.c`。

- [原生 C 编辑器](../../code/tools/theme_compiler/AGENT.md)从 [固定参考工程](../../themes/README.md) 和 doc/round66/assets 创建独立项目。agent.py 调用 simulator.py 和 build.sh，回归见 code/tests/agent_theme.py。新 C 编译进应用。
- [工坊](../../code/tools/theme_compiler/theme.html)优先展示 032、040、001。workshop.py 读取本地 Git 工作区，--index 更新页面索引。改技能后重新生成工坊，核对正文和链接。
- [原生资源切换](../theme-wifi/native.md)使用 BK7258_THEME_NATIVE=1。黑白五页内置，手机只切换登记原包。不要混用单主题安装程序和多主题 U2 分区。

[仪表开发技能索引](../skills/README.md) · [星月夜双核仪表接手指南](../performance/starry-night/README.md) · [性能基准与日志](../performance/starry-night/benchmarks.md)


先看 [代码目录与测试](../../code/README.md)。新增外置主题时核对 `code/scripts/theme_catalog.py`、资源描述、固件绘制实现及主机检查。修改 AP 编译依赖时检查 `ap/cmake/sources.cmake`。协议实现和构建产物不进仓库。

## 改了什么，跟着改哪里

| 本次变化 | 直接维护的文件 | 同步检查 |
| --- | --- | --- |
| 功能、按键、绑定、演示逻辑 | [操作图解](../showcase/guide.md) 的步骤、按键表、状态说明 | [首页](../../README.md)「快速上手」「仪表页面」「项目进度」。只更新受影响的部分 |
| 页面布局或图标 | `doc/showcase/pages/01.png` 至 `06.png`，依次为仪表、电芯、保护板连接、控制器连接、诊断、设置 | 搜索、列表、确认、选择、姿态图分别为同目录的 `search.png`、`list.png`、`bind.png`、`select.png`、`tilt.png`。连接状态对照图为 [link.png](../bk7258-fuchun-20261214/link.png) |
| 新增主题、手动调整、首次上板 | 按下方主题规则更新 [首页图库](../../README.md#主题图库) 和 [展示说明](../showcase/README.md) | 核对封面图注、来源、分组、数量、图片替代文字。首次上板还要核对「固件与烧录」及项目进度 |
| 固件定版或修复 | [版本记录](../releases/changelog.md) 写明日期、主题、变化、验证范围。定版时更新对应主题说明 | 有新归档才更新 [版本索引](../releases/README.md) 和校验清单。安装依赖或步骤变化再改 [烧录说明](../releases/flashing.md) |
| 发布或替换固件包 | `releases/<主题>/SHA256SUMS` 记录实际 ZIP 与包内镜像。现有 [Fuchun](../../releases/Fuchun/SHA256SUMS) 和 [StarryNight](../../releases/StarryNight/SHA256SUMS) | 一个主题一个包。保留历史版本对应关系。实际发布并验证附件后，再在版本索引和首页贴下载链接 |
| 硬件、外壳、装配、实拍 | [主板记录](../revc-jlc-20261128/README.md)、[配件指南](../bk7258-enclosure-hardware-20261214/BK7258_外壳模型参数与配件选型指南.md)、[交互装配](../bk7258-enclosure-hardware-20261214/assembly_interactive.html) | 首页「装配动画」、展示说明和进度。渲染图在 `doc/showcase/images/`，动画在 `doc/showcase/animations/assembly.gif` 和同名 MP4。实拍单独标注 |
| 新增长期文档或目录变更 | [文档导航](../README.md) 增加入口，并更新本表中变化的路径 | 首页只链接用户和开发者常用资料。实验日志留在任务目录 |

## 主题编号与来源

- **制作方式与验证进度分开记。** 作者确认首批 42 套中，**32 富春山居图、40 凯风快晴**由作者手动调整，其余 40 套为 AI 自动生成。**01 星月夜**是 AI 生成且已上板的例子。后续以作者确认及实际验证记录为准，不能从上板、提交者或文件时间推断制作方式。
- 新主题编号至少两位。先查 `doc/showcase/themes/gallery/` 的首批 42 套和 [43～108 号主题](../showcase/round66/README.md)，取未占用的新号。调整已有主题保留编号。同一主题在首页图库中只展示一次。移入已上板组时从预览组移除，同时改组标题、总数和图注。
- 43～108 号从本地 LVGL 模拟结果导出。[公开图鉴](../showcase/round66/README.md)的 `home/` 存[首页动图](../round66-motion/README.md)（编号.png）及原版静帧（编号.webp），`sheets/` 存分组图和总览，`index.html` 内嵌离线预览。[历史校验索引](../releases/round66.md)保留已下架固件的记录，校验清单在 `releases/Round<编号>/SHA256SUMS`，目录编号沿用原图编号，附件名用三位编号。[车速指针](../showcase/round66/README.md#车速指针)的图案由 `code/scripts/round66_pointers.cjs` 生成，`round66_pointer.h` 绘制，`doc/round66-pointers/` 存边界检查和放大对照。53 套指针版更新后，原版校验保留在对应目录的 `original-20261217/SHA256SUMS`。状态图标对照见同目录 `signals-*.png`。仪表代码为 `round66.h`、`round66_motion.h` 和 `round66_icons.h`，主题资源在 `doc/round66/assets/`，构建流程见[动效说明](../round66-motion/README.md#生成与核对)。原图 ZIP 在 `doc/round66/gallery/`，只收录 PNG。更新时同步核对编号、分类、页面顺序和下载内容，保留首批 39 套 APNG。
- 主干星月夜首页使用 [Scene21 动图](../starry-five/firmware/scene21.webp)，更新时按[导出说明](../starry-five/firmware/README.md#scene21-主干预览)同步静帧和显示设置。下列预发布素材只用于旧版对照。
- 星月夜五页试用版见 [操作和构建](../starry-five/firmware/README.md)。页面逻辑在 `ui/five_page/navigation.h`，主机测试用 `ROUND_HOST_ID=1`，流动星空版由 `doc/starry-five/flow.cjs` 同步生成交互稿用的路径和固件用的 `themes/001-starry-night/generated/flow.inc`。本地包单放 `firmware/starry-five/flow/`，固件动图见 `doc/starry-five/firmware/1.png` 和 `attitude.png`，纯背景和局部见 `doc/starry-five/sky.png` 和 `village.png`。校验存入 `releases/StarryNight/20261218-flow/`，首版五页校验保留在 `20261217-five/`。八页版附件和校验仍对应原发布记录。
- 首页 39 套设计预览使用 `doc/showcase/themes/gallery/NN.png`（循环 APNG），同编号的 `NN.webp` 保留为早期静态图。修改动效后按[导出说明](../bk7258-motion-gallery-20261214/README.md#首页动态图库)更新对应 PNG，核对动画播放、透明边缘和编号。凯风快晴静帧用 `doc/showcase/themes/kaifeng.png`，星月夜旧版静帧用 `doc/showcase/themes/starry.png`。星月夜已撤下旧八页图，`doc/starry-20261217/` 保留资源脚本和历史版本入口。校验清单按日期存入 `releases/StarryNight/` 子目录。旧六页版的实板记录与新版分开。保留图鉴原稿 `gallery/40.webp`、`gallery/32.webp` 和 `gallery/01.webp` 作对照。**页码与主题编号是两套编号。**
- 富春山居图、凯风快晴两套作者手调主题的新版各用一张三列表，保持和星月夜相同的五页顺序。动图、箭头图、构建和验证见 [五页版](../landscape-five/README.md)。编译编号为 32、40，交互共用 `ui/five_page/navigation.h`，动效在 `themes/landscape/motion.h` 和 `kaifeng.c`。校验按主题存到 `releases/Fuchun/20261218-five/` 和 `releases/Kaifeng/20261218-five/`。同步检查首页、操作图解、调整对照与版本记录。
- 历史富春六页、凯风八页的 GIF 和静帧保留在原路径，仅供旧版构建、实板记录和操作对照。
- `01-18.webp` 和 `19-42.webp` 是首批六页设计长图，位于 `doc/showcase/themes/`。第二张的行号加 18 才是主题编号。新增主题不会自动进入旧长图，按实际收录范围标注。

## 从哪里查实现

主工程在 [code/projects/wb5e_lvgl/ap/](../../code/projects/wb5e_lvgl/ap/)。下表中未写路径的 C 文件均在此目录。

| 要核对的内容 | 先看这里 |
| --- | --- |
| 圆屏仪表设计技能 | [技能入口](../skills/round-dashboard-ui/SKILL.md)、[原画动效与读数改版](../skills/round-dashboard-ui/references/painted-theme.md) 和 [IMU 驻车姿态页绘制](../skills/round-dashboard-ui/references/imu-attitude.md)。姿态页的取样和刻度变换对照 `kaifeng.c`，模拟帧见 `doc/bk7258-kaifeng-20261214/imu-pitch.png` 和 `imu-status.png` |
| 翻页、长短按、车速、演示 | `ap_main.c`、`dashboard_model.c`、`hyperx_speedometer.c`，编码器输入见 [wheel_test.c](../../code/projects/bk7258_screen_test/ap/wheel_test.c) |
| 电池、控制器、诊断、设置 | `bms_page.c`、`bms_bluetooth_page.c`、`display_pref.c`。公开版使用 `bms_ble.h` 和 `bms_ble_offline.c`。设备通信和绑定存储在仓库外，私有构建先按[双协议指南](../rust-build/README.md)核对 [device_links.py](../../code/scripts/device_links.py) 的配置选择和最终链接，公开构建使用离线接口，禁止提交私有实现及 SDK 副本 |
| 凯风快晴 | `kaifeng.c`、[主题资源与验证](../bk7258-kaifeng-20261214/RELEASE.md)。外置版见[启动验证](../bk7258-kaifeng-nor-20261215/README.md)、`kf_boot.h`、`code/scripts/pack_kaifeng_nor.py` 和 `code/projects/bk7258_bms_nor_install/ap/kaifeng_install.c`。PSRAM 分区和双核校验见[16 MiB 实板记录](../bk7258-psram16-20261215/README.md)。旧版单独保存八页图。第 8 页沿用 ui-07.png，方形山景由 pack-terrain.py 打包为 kaifeng_terrain.inc，通用图解仍以富春为例 |
| 主题设计预览 | [随速动效](../bk7258-motion-gallery-20261214/README.md) 的 build.cjs 引用[自由布局](../bk7258-free-dials-20261214/README.md)的字图、插画和仪表代码，以及 bk7258-starry-sun-20261214/sun.js。compare.cjs 对照[首批四套动效](../bk7258-speed-art-20261214/README.md)。变更时同步离线页、相关视频和对照图，浏览器预览与固件记录分开维护。 |
| 富春、姿态、星月夜 | `fuchun.c`、`sc7a20.c`、[富春构建资源](../bk7258-fuchun-20261214/RELEASE.md)、[星月夜资源](../bk7258-starry-night-20261212/README.md)、[星月夜安装与打包](../bk7258-starry-deploy-20261212/README.md) |
| 编译、外部字库与图片 | [build.sh](../../code/scripts/build.sh)、[打包脚本目录](../../code/scripts/)、[NOR 安装器](../../code/projects/bk7258_bms_nor_install/ap/ap_main.c)。PCB1_2 用 QSPI1，早期 WB5E 的 QSPI0 接线不适用 |
| 外壳模型与渲染 | [建模脚本](../../外壳/bk7258_enclosure.py)、[模型目录](../../外壳/BK7258_Motorcycle_Enclosure_RevC/)。目录名沿用 RevC，结构版本查配件指南 |

`doc/showcase/` 存展示副本。构建脚本仍直接依赖部分带日期的 `doc/` 目录，整理文档时保留这些路径。根目录 `firmware/` 是本地构建和归档区，`releases/` 存公开校验清单，`doc/releases/` 存版本与烧录说明。

## 提交与复核

1. **提交前**用 `git status -sb`、`git diff --stat` 确认范围。对照上表按路径暂存，混合修改用 `git add -p`。检查 `git diff --cached --name-status` 和 `git diff --cached --check`。不要夹带本地凭据、测试日志、备份或未授权发布的固件。
2. **核对证据**。界面模拟、主机测试、编译、实板、实车和公开发布分别记录。页面变化检查桌面和窄屏、相对链接、图片大小写及是否纳入 Git。换包要对实际文件重算 SHA-256，并检查安装脚本是否仍引用旧值。
3. **提交后**用 `git show --stat -1` 对照上表查漏，再用 `git status -sb` 确认原有改动仍在。遗漏的说明或素材另作补充提交。不要把其他人的未提交内容一并带入。
4. **已获授权并推送后**核对 `git rev-parse HEAD` 与 `git ls-remote origin refs/heads/main`（推送到其他分支时替换分支名）。改过首页就检查 GitHub 实际渲染、图片和锚点，发布过附件就检查下载及校验值。交代提交号、已验证内容和待验证项。
