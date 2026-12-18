# Agent 主题编辑器

在 BK7258 仓库根目录操作。入口是 [agent.py](agent.py)，无需启动网页或连接模型服务。先读 [圆屏设计技能](../../../doc/skills/round-dashboard-ui/SKILL.md)，找出原画需要保留的主体、可排字的留白和可以随车速变化的区域。

## 两条命令

```sh
python3 -B code/tools/theme_compiler/agent.py init build/my-dial --image landscape.jpg
# 编辑 build/my-dial/layout.json 和图像，再运行
python3 -B code/tools/theme_compiler/agent.py build build/my-dial --preview
```

省略 --image 可从原版富春山居图起步。init 只创建新目录。第一步生成的布局是起点，请按原画调整。第二步可反复运行。依赖 Python 3.10+ 和 Pillow。若 build/native/032.bktheme 不存在，工具按仓库原始资源生成基包，参考 Pillow 12.3.0。无需构建其他主题。

--preview 在已配置 [LVGL 主机环境](../../../doc/theme-wifi/native.md) 的 Linux 或 WSL 下运行。输出 out/theme.bktheme、五页 PNG、停车和高速 PNG、motion.webp。首页用 68 km/h，动画用 104 km/h，快速档用 138 km/h。去掉 --preview 可单独打包，不更新旧预览。只分发同一轮生成的结果。

## 编辑什么

| 工程文件 | 内容 |
|---|---|
| home.png | 360×360 首页原画。避免画死数字、故障状态或光标 |
| scene.png | 456×456 驻车姿态图。中心 360×360 对齐首页，四周留足旋转和俯仰余量 |
| page.png | 240×240 电芯、车辆、设置和启动共用底图 |
| nums.png | 820×100 透明数字图，0 到 9 横排，每格 82×100。可用工坊字体编辑器导出的 PNG。换图后按原画重选字体 |
| layout.json | 屏幕坐标原点在左上，坐标和尺寸用整数。保持 version 为 1 |

| 字段 | 含义 |
|---|---|
| speed | 中心 x、y，基准高度 24–115、总宽 36–240。显示高度为基准的 1.1 倍，单字宽为总宽除以 2 或 3 |
| unit、gear | 各自为中心 x、y、字号。单位 12–32，档位 12–40 |
| lamp、devices | 灯组中心 x、y。两个设备图标依次为控制器 x、BMS x、共用 y |
| read | 电压或电量 x、y，电流 x、y，共用字号 12–32 |
| light | 亮底用 true，深底用 false。控制文字对比度 |
| gauge、points | none、leaves、dots、line 四选一。按从低到高的车速排列 2–96 个 [x,y] 点，坐标 0–359 |
| max_kmh、accent、hot | 满刻度 1–999，刻度色和当前指示色为 #RRGGBB。原版 24 叶和原配色在 160 km/h 量程保留手调渐变 |
| motion、focus | still 静止，ripple 在 focus 的 [x,y] 处绘制局部涟漪。river 的山雾、水纹和芦苇位置只适合富春山居图原构图 |

## 交付

1. 检查五页、停车、三位数、灯光、告警位置、姿态边缘和数字辨识度。发现遮挡先改工程，重新生成。坐标校验不能代替目视检查。
2. 交付完整可编辑目录和 out/theme.bktheme。包使用 BKN2 标志 3，适用于支持 Agent 布局的 BK7258_THEME_NATIVE=1 固件。通过 [WiFi 主题页](../../../doc/theme-wifi/native.md) 安装到 U2。也可通过离线分区工具生成配套 U2 文件。固件不执行用户脚本。
3. 改图、排版、刻度和内置动效选择不需要再编译固件。新增绘制算法或改变其他四页的控件布局需另改固件。没有授权时只生成文件，不操作设备。

回归入口为 python3 -B code/tests/agent_theme.py。模拟安装时把新包追加在 build/testnative build/native/*.bktheme 命令后。
