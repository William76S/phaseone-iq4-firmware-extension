# IQ4 7.0.25：Dual EXP 长曝光限制修正

2026-10-12 · P1Linux/IQ **7.00.25** · System **9.00.25**。

此前扩展将原厂长曝光边界的负快门刻度截为0；0代表1秒，因此把“初始帧时间×曝光倍率”错误压到1秒以内，+5EV时尤其会强制缩短初始帧。另一个初始帧setter检查也错误要求该乘积≤1秒。本版删除这两个限制，保留负刻度对应的正常长曝光。

初始帧继续遵守原厂当前快门和传感器读出范围；第二帧按初始帧×2^EXP交给原厂快门量化器和长曝光配置。+5EV对应32倍。没有新增第二帧的1秒上限，也没有改动原厂两帧采集、RAW位深、融合、Black Ref、校准或热保护。

原厂快门表会取整：例如初始0.8秒、+3EV的目标6.4秒在原厂表显示约6秒；+5EV目标25.6秒显示约25秒。如果原厂初始边界允许1秒，+5EV的目标32秒量化为30秒。这是原厂量化行为，不是重新限制第二帧；实际两帧采集时序仍须实机验证。[原厂指令与表证据](../analysis/firmware/dual_exposure_limits_93/README.md)

保留现有加减控件和图标对齐、0.3EV步进及+5EV上限；长按沿用原厂重复步进。JPEG Only仍提示需要IIQ／IIQ+JPEG。7.0.24已由用户确认的JPEG俯仰校正及其他功能继续保留。

## 验证

34组正式主机检查及57项工具检查通过；Dual EXP包含141项行为/边界用例。旧源码运行新范围回归确定失败。本版两次完整源码构建各174对象、101 hooks，逐对象/User/FWP一致；没有连接或写入相机。原厂指令模拟与本次扩展主机测试分开记录，不代表传感器实拍。[验证记录](verification_7.0.25/README.md)

## 装机确认

进入原厂Dual Exposure，先选允许的较慢初始快门，再把EXP从+3.0调到+5.0：初始快门不应因第二帧超过1秒而被缩短，右侧长曝光应超过1秒。保存IIQ，核对正常拍摄、回放及关机；再用较快快门确认加减与曝光差正常。无需为此更改原厂RAW格式或安全设置。

[安装与恢复](../deploy/iq4_7.0.25/README.md)

## English

The extension incorrectly clamped negative long-exposure shutter ticks to zero (one second) and constrained base time × ratio to one second. Both restrictions are removed. The base keeps its native shutter/readout bounds; the gain exposure uses the selected ratio (32× at +5EV), the original shutter quantizer and native long-exposure bounds. Native acquisition, fusion, RAW, Black Ref and thermal protection are unchanged. Table rounding remains: 0.8s × 32 targets 25.6s and quantizes to approximately 25s. Host and native-instruction checks pass; this build has not been tested on the camera.
