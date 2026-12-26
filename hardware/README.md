# 硬件

## V1 · NE555 实物版

- [嘉立创 EDA 专业版可编辑工程](v1/V1.eprj2) · [12 月 11 日可导入归档](v1/V1_2026-12-11.epro2)
- [原理图导出](v1/schematic-2026-11-06.svg) · [PCB 预览](v1/pcb-2026-11-08.png) · [板卡斜视](v1/photos/board-front.jpg) · [板卡俯视](v1/photos/board-top.jpg)
- 11 月 16 日导出：[Gerber](v1/exports/Gerber_PCB_2026-11-16.zip) · [网表](v1/exports/Netlist_PCB_2026-11-16.tel) · [BOM](v1/exports/BOM_Board2_PCB_2026-11-16.xlsx)
- 11 月 29 日导出：[另一版 BOM](v1/exports/BOM_Board2_1_PCB_1_2026-11-29.xlsx)

图库和制造导出保留原日期，原生工程晚于部分导出。复制作板时从同一工程版本重新导出 Gerber、BOM 并核对版图。

主链路为 **NE555 → 40T → 声学路径 → 40R → TL082 → 二极管包络检波 → LM393 → STM32F103**。PB8 控制发射使能，比较器输出经 3.3 V 上拉送入 PA0 / TIM2_CH1。5 V 为入口供电，V1 电源设计包含 3.3 V 核心板支路及 9 V 模拟前端支路。跳线和上电检查见 [V1 调试 SOP](../debug/v1-sop.md)。

## V2 · 定时器驱动与波形诊断

- [嘉立创 EDA 专业版可编辑工程](v2/V2.eprj2) · [PCB2 可导入工程归档](v2/V2_PCB2_Released.epro2)
- [单页原理图](v2/schematic.png) · [装配图](v2/assembly.pdf) · [测试点图](v2/test-points.png)
- [Gerber](v2/production/V2_PCB2_Gerber.zip) · [BOM](v2/production/V2_PCB2_BOM.csv) · [贴装坐标](v2/production/V2_PCB2_CPL.csv)
- [工程原理](v2/V2_工程设计原理.md) · [装配与器件核对](v2/V2_原理图核对与装配依据.md) · [ERC 与网表](v2/erc-and-net-check.json) · [PCB DRC](v2/pcb-drc.json)
- [V2 调试 SOP](../debug/V2_PCBA调试SOP.md)

V2 用 STM32 定时器与 TC4427A 驱动发射探头，接收侧保留比较器边沿计时，并增加 ADC 波形诊断。记录覆盖工程检查与制板资料。声学实测见后续实板验收。

## 早期分板参考

[模拟板原理图](legacy/analog-schematic.pdf) · [数字板原理图](legacy/digital-schematic.pdf) · [数字板 PCB](legacy/digital-pcb.pdf) · [Multisim 仿真 1](legacy/simulation-1.ms14) · [Multisim 仿真 2](legacy/simulation-2.ms14)
