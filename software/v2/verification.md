# V2 固件实现与验证记录

目标器件为正式 PCB2 上的 STM32F103C8T6。固件单独保存在 software/V2_Firmware。硬件依照 verification/V2_working_netlist.enet。后续变更按这份记录更新，不覆盖 V1。

| 资源 | 功能 |
| --- | --- |
| 8 MHz HSE、PLL ×9 | SYSCLK 72 MHz，APB1 36 MHz，TIM2/TIM3 72 MHz，ADC 12 MHz |
| PA8 / TIM1_CH1、PB8 | 40 kHz 突发与发射使能。TIM1 单次模式和重复计数器限定 12 个周期，普通上电保持 PB8 低 |
| PA0 / TIM2_CH1 | 1 µs 时间刻度，记录比较器下降沿。消隐、超时和预先低电平分别报告 |
| PA1 / ADC1_IN1 | TIM3 更新触发每 5 µs 一次，DMA1 Channel1 保留 4096 个 12 位样本 |
| PA2/PA3 / USART2 | 115200 8N1，接收单字符命令并按请求发一帧，帧头、采样相对时间和 CRC |
| PB6/PB7 / I2C1、PB9 | OLED 0x3C，单传感器 DS18B20，复用已验证的 V1 驱动和 CRC 温度解码 |
| PA9/PB13/PB14、PC13 | 低有效三键，保存到 RAM 的长宽高，心跳 LED |
| PA13/PA14/NRST | SWD 程序和断点调试 |

实现顺序为定时器/ADC 序列、前台任务、波形协议、CubeMX 配置与 Keil 工程，再执行编译和可运行测试。首沿、采样触发、模拟延迟和声学极限要到实板复核。


## 编译与软件检查

- 实际通过 STM32CubeMX 6.18.1 / STM32CubeF1 V1.8.7 生成。ADC1 正常选择 PA1，TIM1 为 PWM2、CCR1=900，TIM2 下降沿，TIM3 更新触发 ADC。DMA1 Channel1 为普通模式、半字搬运，IRQ 已生成。17 个 MCU 走线信号按封装脚号与原生 CubeMX CSV 逐脚相等。
- Keil MDK ARMCLANG 6.21 完整重建。0 错误，1 条告警来自原版 ST HAL ADC 扩展源文件的额外括号，保留库原文。Flash 34,792 / 65,536 B，SRAM 含静态数据与栈 12,032 / 20,480 B。HEX 校验和、起址、复位入口和栈指针通过。
- 实际 C 换算代码在 ARM 编译中通过 6 组距离向量。波形工具通过 7 项可执行测试，涵盖 4096 点帧、零点帧、分段读取、错位同步、CRC/长度损坏及 CSV/SVG。已有验证为软件检查。
- 工程入口 software/V2_Firmware/V2_Firmware.ioc 和 software/V2_Firmware/MDK-ARM/MDK-ARM/V2_Firmware.uvprojx。Keil 多一层 MDK-ARM 是当前 CubeMX 生成路径。固件在 software/V2_Firmware/firmware，验证在 verification/V2_firmware_verification.json、V2_Keil_build.log 和 V2_firmware_tests.log。
- OLED 与 DS18B20 驱动及其 V1 逻辑/延时头文件均为原字节副本。I2C 在启动且 BUSY 时最多尝试一次 ES096 开漏恢复，外设异常不阻塞测距。GPIO、计时、串口、探头和供电波形需要实板确认。
- 上电若按住 KEY1，程序进入暂停自动测距的台架状态。命令 R 切换自动，S 返回状态，P 单次发射，W 声学采样，I 电注入采样。I 会关闭自动测距直到显式恢复，且采样期间 PB8 保持低。
