# V1 实物与实测

[实物斜视](Photos/Board-Angled.jpg) · [实物俯视](Photos/Board-Top.jpg) · [三向测量结果](Videos/Three-Dimension-Results.mp4) · [设备运行与按键演示](Videos/Controls.mp4)

三向结果视频展示测量完成后 OLED 上保存的长、宽、高。按键视频展示设备亮屏运行和按键交互。

## 示波器波形

| 发射 | 接收 | 放大 | 检波 | 比较器 |
| --- | --- | --- | --- | --- |
| [![发射方波](Waveforms/01-Transmit.jpg)](Waveforms/01-Transmit.jpg) | [![接收信号](Waveforms/02-Receive.jpg)](Waveforms/02-Receive.jpg) | [![放大输出](Waveforms/03-Amplify.jpg)](Waveforms/03-Amplify.jpg) | [![检波包络](Waveforms/04-Envelope.jpg)](Waveforms/04-Envelope.jpg) | [![比较器脉冲](Waveforms/05-Comparator.jpg)](Waveforms/05-Comparator.jpg) |
| NE555 方波，实测 39.80 kHz | 40R 探头的毫伏级交流信号 | TL082 放大后的交流信号 | 二极管检波后的包络 | LM393 输出的有效低脉冲 |

各环节按调试照片顺序和原理图标注。[打开原理图](../Hardware/Schematic.webp)
