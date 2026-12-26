# 固件与上位机

## 构建

1. 在 Keil MDK 中打开下表的工程文件。工程配置为 STM32F103C8、Arm Compiler 6.21、`Keil.STM32F1xx_DFP.2.4.1`。
2. 选择目标后执行 Build。对应的 `.ioc` 可用 STM32CubeMX 查看引脚与时钟。重新生成前先备份工程，保留用户代码区和独立应用模块。
3. 根据 [V1 调试 SOP](../debug/v1-sop.md) 或 [V2 调试 SOP](../debug/V2_PCBA调试SOP.md) 核对供电与 SWD，再烧录相应版本。

| 固件 | Keil | CubeMX | 已归档 HEX |
| --- | --- | --- | --- |
| V1 整机 | [工程](v1/MDK-ARM/chaoshengbo.uvprojx) | [配置](v1/chaoshengbo.ioc) | [正常](v1/firmware/V1_Normal.hex) · [仅发射](v1/firmware/V1_TxOnly.hex) |
| V2 整机 | [工程](v2/MDK-ARM/MDK-ARM/V2_Firmware.uvprojx) | [配置](v2/V2_Firmware.ioc) | [固件](v2/firmware/V2_Firmware.hex) |

V1 的回波捕获位于 [ultrasonic.c](v1/MDK-ARM/ultrasonic.c)，测距、按键和 OLED 页面逻辑位于 [v1_app.c](v1/Core/Src/v1_app.c)。长宽高保存在 Flash 中，可用按键录入或清除。分项调试源代码保留在 [V1 发射频率测试](v1-tx-frequency-test) 与 [V1 软件 I²C 测试](v1-soft-i2c-test)。

V2 的 [回波波形工具](v2/Host/README.md) 通过串口读取 ADC 帧，可导出 CSV 或绘图。详见 [V2 固件验证记录](v2/verification.md)。

HAL 和 CMSIS 源码随对应工程保留。许可与上游声明见 [第三方说明](../THIRD_PARTY.md)。
