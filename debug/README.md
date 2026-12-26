# V1 调试与实物验证

测点命名采用 [V1 原理图](../hardware/v1/schematic-2026-11-06.svg) 和 [调试 SOP](v1-sop.md) 的信号链。照片依次对应下列环节。单通道照片的探头落点未逐张入镜，器件引脚为该级在原理图上的对应测点。

| 顺序 | 信号 | 波形说明 |
| --- | --- | --- |
| 1 | 发射方波 · NE555 OUT / 40T 驱动 | [照片](waveforms/01-tx-40khz.jpg) · 示波器自动读数 39.80 kHz、53.26% 占空比、4.00 Vpp，20 µs/格，DC 耦合。 |
| 2 | 接收探头 · 40R 输出 | [照片](waveforms/02-receiver.jpg) · 20 mV/格、20 µs/格、AC 耦合，可见毫伏量级的近似正弦信号。 |
| 3 | 放大输出 · TL082 输出、D1 前 | [照片](waveforms/03-amplifier.jpg) · 200 mV/格、20 µs/格、AC 耦合，幅度增大并出现波形失真。AC 耦合画面无法用于读取直流偏置。 |
| 4 | 检波包络 · D1 后、R17/C24 节点 | [照片](waveforms/04-envelope.jpg) · 200 mV/格、500 µs/格、AC 耦合；可见波包对应的包络抬升和回落。最后一张附件是同一画面。 |
| 5 | 比较器数字脉冲 · LM393 SIG_OUT / PA0 | [照片](waveforms/05-comparator.jpg) · 1 V/格、1 ms/格、DC 耦合；空闲为高，有效信号表现为低脉冲，高电平约 3.16 V。固件以发射至有效下降沿的时间计算距离。 |

<p>
  <img src="waveforms/01-tx-40khz.jpg" alt="发射方波" width="160">
  <img src="waveforms/02-receiver.jpg" alt="接收信号" width="160">
  <img src="waveforms/03-amplifier.jpg" alt="放大输出" width="160">
  <img src="waveforms/04-envelope.jpg" alt="模拟包络" width="160">
  <img src="waveforms/05-comparator.jpg" alt="比较器输出" width="160">
</p>

接收链的自动频率和峰峰值显示与屏幕刻度不一致时，以耦合方式、刻度和波形形状描述。单通道照片缺少发射与回波的共同时间基准，无法据此计算距离或增益。

## 实物视频

| 视频 | 画面内容 |
| --- | --- |
| [三向测量结果 · MP4](videos/01-three-dimensions.mp4) | 测量完成后拍摄的 OLED 结果，含已保存的长、宽、高。取景时设备持续运行，拍摄未覆盖逐方向测量过程。 |
| [设备运行及按键 · MP4](videos/02-controls.mp4) | 保留原片前 8.9 秒的板卡、亮屏和按键交互。随后是纸板试测，末尾画面显示 `TIMEOUT`，该段已裁去。 |

- [V1 调试 SOP](v1-sop.md) · [V1 实测记录表](v1-record-template.csv)
- [V2 到板调试 SOP](V2_PCBA调试SOP.md)
