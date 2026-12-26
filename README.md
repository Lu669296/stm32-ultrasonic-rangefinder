# STM32 超声波测距仪

<p align="center">
  <img src="V1/Demo/Photos/Board-Angled.jpg" width="260" alt="超声波测距仪 V1 实物斜视图">
  <img src="V1/Demo/Photos/Board-Top.jpg" width="460" alt="超声波测距仪 V1 实物俯视图">
</p>

**V1 成品** · 基于 STM32F103 的超声波飞行时间测距仪。OLED 显示距离和温度，按键可保存三个方向的测量结果，并计算面积与体积。

[观看三向测量结果](V1/Demo/Videos/Three-Dimension-Results.mp4) · [观看设备运行与按键演示](V1/Demo/Videos/Controls.mp4)

## 硬件与固件

| 内容 | 项目文件 |
| --- | --- |
| 硬件 | [原理图与 PCB 预览](V1/Hardware/) · [嘉立创 EDA 工程](V1/Hardware/Rangefinder.epro2) |
| 固件 | [源代码](V1/Software/) · [Keil 工程](V1/Software/MDK-ARM/chaoshengbo.uvprojx) · [烧录文件](V1/Software/Firmware.hex) |
| 实测 | [发射、接收、放大、检波和比较器波形](V1/Demo/) |

NE555 产生约 40 kHz 的发射信号。回波经过放大、检波和阈值比较后，由 STM32 的 TIM2 捕获有效边沿，结合 DS18B20 温度换算距离。

## V2 · 工程版

V2 采用 STM32 定时器和独立驱动发射超声波，并通过 ADC、DMA 和串口采集回波波形。实物展示待补。

[原理图与 PCB](V2/Hardware/) · [固件源码](V2/Software/)

原创硬件采用 [CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt)，原创固件采用 [MIT](LICENSE)，原创说明与影像采用 [CC BY 4.0](LICENSES/CC-BY-4.0.txt)。[第三方材料](THIRD_PARTY.md)
