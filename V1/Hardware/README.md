# V1 硬件

[下载嘉立创 EDA 专业版工程](Rangefinder.epro2)

## 原理图

![V1 原理图](Schematic.webp)

## PCB

顶层和底层均铺 GND 铜，嘉立创 DRC 已确认地网连通。

![V1 PCB](PCB.webp)

嘉立创 DRC 仍报告原理图与 PCB 网表不一致，涉及部分 5 V 电源连接、OLED 信号及 PCB 上的 C5、C6。制板前需核对这些连接。
