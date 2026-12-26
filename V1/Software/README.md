# V1 固件

[Keil 工程](MDK-ARM/chaoshengbo.uvprojx) · [CubeMX 配置](chaoshengbo.ioc) · [烧录文件](Firmware.hex)

| 源文件 | 功能 |
| --- | --- |
| [v1_app.c](Core/Src/v1_app.c) | 整机状态、按键与显示 |
| [ultrasonic.c](MDK-ARM/ultrasonic.c) | 发射使能、回波边沿捕获与距离换算 |
| [ds18.c](DS18B20/ds18.c) | 读取 DS18B20 温度 |
| [oled.c](oled.c) | OLED 显示驱动 |
