# BK7258 仪表 RevE 硬件存档

用嘉立创 EDA 专业版导入 [BK7258-RevE.epro2](BK7258-RevE.epro2)。工程包含历史板版次，本次请打开 BK7258_Carrier_RevE_JLC 下的 BK7258_Carrier_RevE_SCH 和 PCB1_3。

## 2026-12-19 设计进度

保留 U2 的 16 MiB QSPI NOR，增加 U11 华邦 W25N01GVZEIG（C907680，128 MiB SPI NAND）。C33、C34 并联在 3.3 V 与地之间，R43 至 R45 分别上拉 CS#、WP# 和 HOLD#。R42 为 22 Ω 时钟串阻，芯片侧网络名为 SPI_NAND_CLK。

**尚未完成接线，不能直接打样。** PCB1_3 已包含新增元件，以下为待接入 U1 的 SPI0 网络。完成后需同步原理图与 PCB，复核布局、布线并执行 ERC 和 DRC。

| U1 焊盘 | GPIO | 待接网络 |
| --- | --- | --- |
| 28 | P14 | SPI_NAND_SCK |
| 29 | P15 | SPI_NAND_CS_N |
| 30 | P16 | SPI_NAND_MOSI |
| 31 | P17 | SPI_NAND_MISO |

本次只存档硬件设计，未包含 NAND 驱动或固件更新。
