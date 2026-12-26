# V2 固件

[Keil 工程](MDK-ARM/MDK-ARM/V2_Firmware.uvprojx) · [CubeMX 配置](V2_Firmware.ioc) · [烧录文件](Firmware.hex)

| 源文件 | 功能 |
| --- | --- |
| [v2_app.c](Core/Src/v2_app.c) | 测量流程与状态控制 |
| [v2_range.c](Core/Src/v2_range.c) | 定时器发射与回波捕获 |
| [v2_wave.c](Core/Src/v2_wave.c) | ADC 回波采样与串口发送 |
| [v2_wave.py](Host/v2_wave.py) | 串口波形采集与文件导出 |
