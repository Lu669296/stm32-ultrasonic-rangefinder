# V1 code2.0：从这里开始

这是V1实板调试用的软件副本，创建于2026-11-15。原工程保留。引脚按V1最终图，无需为了这份软件重新布线。已做的软件检查见docs中的编译日志/测试记录；还没有连接实板、烧录或验证波形，不能据此宣称1～3m已通过。

## 打开哪两个文件

- Keil：`MDK-ARM/xinshengbei.uvprojx`。
- CubeMX：`xinshengbei.ioc`。
- 关键参数：`Core/Inc/v1_config.h`。
- 学习主线：`main.c`用户区的两个调用 → `Core/Src/v1_app.c` → `MDK-ARM/ultrasonic.c`和`DS18B20/ds18.c`。

不要继续打开父目录的旧工程来编译新代码。副本源码引用和include已核对均在code2.0内。

## 第一次上板用哪个

先按项目V1调试SOP检查焊接、电源、供电针序，三路电源通过后才接核心板和下载器。载板外供3.3V时，不再同时用核心板USB/5V端或下载器3V3输出供电；SWD与板共地，真正VTref按下载器说明接。

1. **先用仅发射版**：`firmware/V1_TxOnly.hex`，无需OLED、温度传感器或回波输入就能使PB8每秒输出约300µs高脉冲。NE555负责生成40kHz，不是PB8生成40kHz。量EN、555 RESET/OUT和探头端。
2. **发射通过后用正常版**：`firmware/V1_Normal.hex`，接好接收、OLED、温度和按键跳线，先在1m硬墙/硬板前调回波与阈值。
3. 正常版是工程默认配置。用Keil直接下载时：先在`v1_config.h`将`V1_TX_TEST_ONLY`设成1，F7编译，再F8下载仅发射；改回0、F7、F8就是正常版。固件目录两份HEX也可交给外援用其现有烧录工具下载，不需要为了本项目新装工具。
4. `firmware`中的AXF与同名HEX匹配，供调试使用。默认MDK输出目录的AXF最终为正常版；不要拿一份源码单步另一份镜像。

两版在软件运行时都默认停发，只在脉冲期间拉高EN；上电复位阶段的停发仍由V1双三极管电路及下拉保障。调试暂停CPU时GPIO可能停在暂停瞬间，暂停不等于正常停发，测时序尽量用正常运行加示波器。

## 跳线保持V1

| H1 | 外设信号 | 核心板GPIO |
| --- | --- | --- |
| 1 | EN | PB8 |
| 2 | SIG_OUT | PA0/TIM2_CH1 |
| 3 | OLED SCL | PB6 |
| 4 | OLED SDA | PB7 |
| 5 | DS18B20 DQ | PB9 |
| 6 | 按键1 | PA9 |
| 7 | 按键2 | PB13 |
| 8 | 按键3 | PB14 |

按实板1脚方向连接；SIG_OUT接MCU前先确认只在约0～3.3V之间变化。LM393用9V供电，但输出上拉仍是3.3V。

## 改了什么，为什么

| 文件 | 改动与理由 |
| --- | --- |
| `MDK-ARM/ultrasonic.c/.h` | 发射前启动TIM2并清零；记录消隐后首个有效下降沿到达时间。删除把回波脉宽当作距离的逻辑；每轮清捕获标志、超时停止、默认EN低。共享中断状态用volatile并在竞争处短暂关中断 |
| `Core/Inc/v1_time.h` | 用Cortex-M3的DWT周期计数器做短微秒延时。由SystemCoreClock换算，不再使用错误方向的SysTick差值，也不清零TIM2 |
| `DS18B20/ds18.c/.h` | 这是Keil真正编译的温度驱动。旧版Delay_us会清零TIM2；新版独立延时，保持开漏、外部上拉，VDD外供。转换启动后等待至少750ms再读取，全9字节CRC、带符号温度及范围检查，错误与正常负温度分开 |
| `Core/Src/v1_app.c` | 一秒一次测距；温度分阶段处理，读取总线安排在捕获停止后；按键1/2/3按下保存长/宽/高，只保存最近有效测量，按住不连续触发；计算面积/体积并显示原始时间 |
| `Core/Inc/v1_logic.h` | 小型可测试逻辑：CRC、温度解码、时间差与按键去抖；不访问硬件 |
| `oled.c/.h` | 保留原字库与绘图API；清GRAM不重复发送空白整屏，每次主循环最多刷新一页，页面间能轮询按键。断线后停止本帧发送，避免反复100ms超时拖慢系统；每秒探测恢复 |
| `Core/Src/main.c` | 用户区只保留应用初始化/循环入口，减少阅读负担，便于CubeMX重新生成时保留 |
| `Core/Src/tim.c`和`.ioc` | 同步PA0的TIM2_CH1下降沿、PSC=71、ARR=65535；PB8仍初始化低。TIM2 72MHz时钟下1计数=1µs，回绕65.536ms，因此不用旧“溢出30ms”注释来超时 |
| `MDK-ARM/xinshengbei.uvprojx` | 添加应用源文件，修正根include为副本相对路径；移除空的构建后命令，保留F103C8的64KiB Flash/20KiB RAM |

原目录还存在`MDK-ARM/ds qi/ds18b20.c`等备份，但Keil没有编译它们，本副本只复制真正使用的驱动。此前SOP根据该备份误写“当前温度驱动用SysTick/100ms转换”，这里纠正：**实际旧工程温度驱动用TIM2且已经等待750ms**，本次修的是计时资源冲突、有效性和阻塞方式，不能把本来正确的750ms当作新修复成果。

## 正常版屏幕怎么看

- `T:25.06C`：有效温度。`T:ERR 20C*`：温度暂不可用，测距暂用20°C，星号明确标出替代；不是传感器测到了20°C。首次启动到首次转换完成前也会显示此状态。
- `D:1.00m OK`：有效距离。`TIMEOUT`：30ms内无有效回波；`RX_LOW`：发射前SIG_OUT已经为低，本轮不发射，先调阈值/查输出；`RANGE`：捕获到边沿但换算超出10～350cm。
- `L/W/H`：已经保存的长宽高；面积A单位m²，体积V单位m³；维度未齐显示`--`。测距/尺寸以厘米分辨率显示，内部先使用原始微秒时间。
- `K:1+`等：最近按了哪个键且保存成功；`K:1-`表示本次没有可保存的有效距离。保存是按键动作，不是自动随当前距离覆盖全部维度。
- `t:5820us`：原始发射到回波时间，20°C附近1m/2m/3m约5.8/11.6/17.5ms。超时不写成0m。
- 初调关闭旧的5点距离滤波，避免全零缓冲或错误限幅掩盖故障。稳定后再按实测噪声决定是否添加滤波。

没有OLED也可运行并在Keil Watch观察`g_v1_debug`：`shot_count`（测量尝试次数）、`raw_tof_us`、`distance_cm`、`receiver_status`、`temperature_valid`、`temperature_error`、`rejected_edges`、`oled_present`及长宽高。状态枚举定义在`ultrasonic.h`和`ds18.h`中。不要边单步暂停边判断实时飞行时间。

## 到板后允许先调的参数

只在`v1_config.h`改参数，再重新编译，避免改错很多文件。

| 参数 | 起始值 | 说明 |
| --- | --- | --- |
| `V1_TX_TEST_ONLY` | 0 | 0正常，1仅发射 |
| `V1_TX_BURST_US` | 300µs | 实测EN长度与约12周期发射；不能相信注释代替波形 |
| `V1_SHOT_INTERVAL_MS` | 1000ms | 起始测量间隔 |
| `V1_RX_BLANKING_US` | 1000µs | 起始消隐值，忽略发射串扰边沿；必须由饱和恢复/回波波形确认，不能消隐到1m有效回波之后 |
| `V1_ECHO_TIMEOUT_US` | 30000µs | 真实截止时间，必须小于16位计数器回绕 |

接收输入按V1预期的空闲高/有效下降沿实现；如果实测相反，应先核对比较器输入及阈值，不盲目翻软件极性。555第一输出边沿相对EN的延迟、模拟滤波延迟和门限误差，均需示波器实测后决定补偿，本版没有凭空添加校准常数。

## CubeMX与Keil如何继续用

IOC保留原引脚与时钟；自定义应用放独立文件，main中的调用放`USER CODE`区。`KeepUserCode=true`，不删除旧生成文件。工程名仍为xinshengbei，目录名为code2.0。

以后在CubeMX打开本目录的IOC，确认Project Manager的输出目录仍是code2.0，工具链MDK-ARM；生成后打开本目录Keil工程。若自定义`v1_app.c`未在工程中，需要重新添加到Application/User组，并确认include包含`../Core/Inc`、`../DS18B20`、`..`、`../MDK-ARM`；不要从原工程目录补include来消除错误。

本次已实际通过CubeMX命令行加载IOC，并在临时副本重新生成初始化代码，确认main用户区的两个应用调用和下降沿设置保留；没有让CubeMX覆盖交付工程。生成验证情况见`docs/cubemx_check.log`与`docs/验证结果.md`，不把生成成功说成硬件验证成功。

## 可重复的软件检查

- `tools/build.ps1`：在PowerShell执行，默认先重编译TxOnly、再重编译Normal，保留两份HEX/AXF，最终MDK输出为Normal。自定义Keil安装位置可改脚本中的uvPath。
- `python tools/verify_project.py`：检查原文件未改、副本路径不越界、IOC/初始化一致、温度驱动不再引用TIM2。
- 可选ARM逻辑回归：Python先运行`tests/get_testdeps.py`，再运行`tests/run_logic_tests.py`，使用ArmClang编译同一份纯逻辑代码并在Unicorn执行，不模拟探头、模拟电路、实际GPIO和传感器时序。普通学习/上板不需要先运行这组测试。
- OLED回归可运行`python tests/run_logic_tests.py . oled`，使用可控I2C替身验证单页发送、缓冲清除和断线后停止发送；不代表已验证真实屏幕。

此轮未操作ST-Link、未烧录、未验证OLED型号/地址及探头量程。两份固件供分段调试使用；电源、波形和正式1～3m误差仍按SOP验收。
