# V1 长宽高掉电保存修改记录

## 问题与目标

上一版用 RAM 缓存最近距离，解决了下一次 TIMEOUT 时距离显示被覆盖的问题。短按保存的长宽高也在 RAM 中，真正断电后无法读回。2026-12-11 确认只需为按键保存的 L/W/H 做掉电保存。D 栏、本次回波时间、HOLD 缓存和成功次数仍按本次上电周期工作。

## 改动顺序

1. 核对 SaveDimension 的原有条件。它只接受当前 US_OK、正距离且仍在原有有效时间窗口内的结果。
2. 在 STM32F103C8 的 Flash 末尾保留两页。Keil 的正常版应用使用 0x08000000–0x0800F7FF。尺寸记录使用 0x0800F800 和 0x0800FC00，每页 1 KiB。
3. 新增 Core/Src/v1_dimensions.c 和 Core/Inc/v1_dimensions.h。每条记录保存长、宽、高（厘米），另有序号、CRC 和提交标志。先写入并读回校验各字段，再写提交标志。一页写满后擦除另一页，最新完整记录在原页保留到新记录成功写入。
4. 在 v1_app.c 的 V1_App_Init() 读回完整记录。初次运行、存储为空或全部记录校验失败时，尺寸从 0 开始。短按保存成功后更新 OLED 所用尺寸，同一组尺寸无需再写 Flash。写入失败时仍显示原记录，按键信息显示 K:-。
5. 原有三个短按分别保存长、宽、高。SW3 长按仍清当前上电周期的距离历史和成功次数。面积和体积由读回的尺寸重新计算。

## 保留的修改材料

- 修改前的完整工程及原固件备份位于 ../../backups/ 目录下的 V1_Normal_before_dimensions_2026-12-11_134516.zip。
- docs/V1_dimensions.patch 保存从修改前工程到本版的源文件和 Keil 配置差异。
- firmware/V1_Normal.hex 和 firmware/V1_Normal.axf 是本版的烧录和调试文件。

## 验证记录

- Keil ARM Compiler 6.21 重新编译，0 错误、0 警告。日志为 docs/build_Normal_dimensions.log。
- 在 Cortex-M3 模拟环境执行 dimensions、logic、oled 三组测试，全部通过。存储测试覆盖空白页、分次保存 L/W/H、相同记录跳过写入、六个半字写入阶段的中断、换页擦除或写入时中断、CRC 校验失败、越界尺寸和序号回绕。模拟使用 Flash HAL 替身。
- 检查 Keil 生成的 HEX 和 AXF。两者载荷一致，共 28,408 字节，占用 0x08000000–0x08006EF7，保存区未被镜像占用。
- 已检查独立测频版和正常版的发射、消隐、回波捕获文件。完整差异见补丁。

## 上板复测

烧录新版，测到有效距离后短按 SW1、SW2、SW3，看到 K:+ 后记下屏幕上的 L/W/H。断开给 MCU 供电的电源和 ST-Link 供电，重新上电后核对三项尺寸。也可以再次量出不同距离，只更新其中一项，然后重复断电验证。以上是实板验收步骤，当前完成的是编译和模拟验证。

后续如需刷固件并保留尺寸，在 Keil 的 Flash Download 中使用 Erase Sectors。Erase Full Chip 会同时擦除已存尺寸。用 CubeMX 重新生成工程后，需核对 Keil 的 IROM1 仍为 0xF800，并确认 v1_dimensions.c 在工程中。

[ST AN2594](https://www.st.com/resource/en/application_note/an2594-eeprom-emulation-in-stm32f10x-microcontrollers-stmicroelectronics.pdf) · [Keil Flash 下载设置](https://www.keil.com/support/man/docs/mcbtsx1001/mcbtsx1001_fp_download.htm)
