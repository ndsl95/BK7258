# 原生 C 主题接入

目标是交付可编辑的 C 工程、五页模拟结果和配套固件。工具在 BK7258 仓库根目录运行，不连接在线模型，不操作主板。请在 Linux 或 WSL 配好 Python 3.10+、Pillow 和现有 LVGL 主机编译环境。build 另需 Beken SDK。原生 C 会在本机编译执行，先审查外部工程。

## 1　看原画，再选基准

先看 [界面技能](../../../doc/skills/round-dashboard-ui/SKILL.md) 与 [编译技能](../../../doc/skills/dashboard-theme-compiler/SKILL.md)。参考素材固定来自仓库 doc/round66/assets/，默认 32。32、40 是作者手调构图，1 是 Scene21 性能基准。查看 [三个工程的 API](../../../themes/README.md)。

```sh
python3 -B code/tools/theme_compiler/agent.py init build/river --base 32
```

换一张图时可在 init 后追加 --image /path/to/photo.png。只处理裁剪与辅助页压暗，不推断风格。新工程写入全新目录，保留原素材。不要在 doc/round66/assets 里直接试验。

## 2　写 C，检查五页

改 theme.c 中的 project_paint，按原画设计运动区域和刻度。可用 project_home 接管完整首页，或用 project_underlay 绘制辅助页。编辑 assets/ 下的画面、数字图与原生打包参数。先确认构图、静止主体和留白，避免将山雾、竹叶、熔岩套在无关原画上。

```sh
python3 -B code/tools/theme_compiler/agent.py preview build/river
```

预览图和动画会自动添加 [© ndsl95 水印](../../../doc/showcase/README.md#预览水印)。自定义工程请使用没有水印的原画，避免把展示图作为设备素材。

打开 build/projects/river/preview/ 的 home.png、cells.png、vehicle.png、imu.png、settings.png、park.png、fast.png、motion.webp。看 0、68、138 km/h 的数字边缘和灯位，检查告警、遮挡、姿态边缘和五页返回路径。动图为 104 km/h 的模拟数据，不代表板上帧率。001 普通主机预览走基础路径，双核合成请另验 Scene21。

## 3　编译交付

```sh
python3 -B code/tools/theme_compiler/agent.py build build/river
```

build 先模拟再串行构建。结果在 `build/projects/river/build/`，可用 `--output` 指向独立目录。交付预览、manifest.json、Serial-Install.zip、WiFi-OTA.bin 和 SHA256SUMS。参考[编译指南](../../../doc/theme-firmware/README.md)核对配对来源并模拟安装。旧格式需显式使用 `--legacy`。

新 C 代码需重新编译。首次串口安装后可通过同一配对的整机 OTA 更新主程序和资源。多主题试验版分区不同，切勿混写。未经授权只产出文件，不刷板、不推送。
