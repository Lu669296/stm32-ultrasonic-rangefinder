# STM32 超声波测距仪

一台基于 STM32F103C8T6 的超声波飞行时间测距仪。V1 使用 NE555 产生约 40 kHz 的发射脉冲串，STM32 捕获接收比较器的下降沿，并在 OLED 上显示距离和保存的长、宽、高。V2 将发射改为定时器与专用驱动，并加入 ADC + DMA 回波采样和串口导出。

<p>
  <img src="hardware/v1/photos/board-front.jpg" alt="V1 实物，斜视" width="270">
  <img src="hardware/v1/photos/board-top.jpg" alt="V1 实物，俯视" width="360">
</p>

| 内容 | 从这里开始 |
| --- | --- |
| 硬件 | [原理图、原生 EDA 工程、PCB、BOM 和制造文件](hardware/README.md) |
| 软件 | [V1/V2 固件、CubeMX 和 Keil 工程、烧录文件与上位机](software/README.md) |
| 调试 | [逐级示波器实测、三向结果视频、按键演示](debug/README.md) |

## 测距原理

发射后，接收探头把回波转换成电信号。V1 经过放大、包络检波、阈值比较后，由 TIM2 记录有效边沿。飞行时间是声波往返目标的时间，距离由 `d = c × t / 2` 换算。固件可根据 DS18B20 温度调整声速。

V1 有实物、逐级波形和 OLED 结果录像。V2 包含制板和软件验证资料，整机装配、声学测试和量程验收待实板验证。调试页同时列出每项证据的范围。

## 许可

- 项目原创硬件设计使用 [CERN-OHL-P-2.0](LICENSES/CERN-OHL-P-2.0.txt)。
- 项目原创固件和工具使用 [MIT](LICENSE)。ST HAL、CMSIS、生成代码及其他第三方材料适用各自的许可或权利声明，见 [第三方说明](THIRD_PARTY.md)。
- 项目原创说明、照片和演示视频使用 [CC BY 4.0](LICENSES/CC-BY-4.0.txt)。
