# XF 自动对焦固件：模块与控制路径解读

2026-10-28。只读原厂包及离线分析；未连接相机、执行对焦、读取设备校准、改变镜头驱动或生成新固件。当前产品版本仍由 `tools/repro/release.json` 定义（本次读取为7.6.4）。

## 实际找到的程序

XFSystem8.02.0内的 `FW5.00.5.FWR` 是XF机身更新包，清单列出 `CpuBoard.bin` 5.00.4、`CpuFpga.bin` 1.09.0、`Ovf.bin` 4.00.6，以及字体/图像资源。既有8.03.3组件比较确认该XF包不变。IQ4后背Linux User不是此机身程序。

`CpuBoard.bin` 为带Thumb启动代码及初始化表的嵌入式程序，不是IQ4的AArch64 Linux ELF。其初始化表包含LZSS式压缩段；原厂解压器运行地址为0x08000c1c、输入文件偏移0x102c。重新实现有界解码，并在主机执行原厂解压函数对六个非空段逐字节核验，全部相同。只模拟纯内存解压，没有执行应用启动或任何硬件操作。原始/展开程序只保存在忽略的本地输入/构建区，不收入发布。

[证据](EVIDENCE.json)记录包、组件、段哈希、内部模块名字、诊断字符串及六段有界反汇编。出现`.cpp/.h`名字说明程序保留了源码定位字符串，不表示取得厂商源码。

## 对焦链的层次

1. **独立AF测量**：`AFSensor`、`AFExposureMeter`、`AFImgLoader`、`AFFrameManager`。有AF曝光时间/模拟增益/数字增益、专用黑帧、FPGA AF PLL锁定、FIFO/DMA及缓冲耗尽诊断。这里的AF黑帧不能混同IQ4主成像传感器的Black Ref。`Ar0134`驱动类存在，但尚未证明各HAP硬件版本具体都用哪颗传感器。
2. **计算离焦量**：`AFAlgorithm`、`AFMath`、`AFCalibration`。程序有MicronsPerDefocusUnit、DefocusPerEncoderTick、MicronsPerEncoderTick诊断以及水平/垂直分区、LowLight、AssistLight、CenterSpot等模式标签。说明存在离焦量与机械编码位置间的换算模型；尚未完整还原相关性计算、阈值和标定格式。
3. **状态机与策略**：`AFCtrlSm`和`AFCtrlRemoteSm`分别提供本地/远程控制结构；`AFStrategyTarget`、`AFStrategyRecovery`及各自辅助灯变体存在。状态日志包含RequestNewMeasurement、HandleStrategy、Move和ProcessingDone等。不能仅凭名字断言远程控制所有场景行为。
4. **运动控制**：`AFMotor`、`AFEncoderCpuBoard`、`AFMotorPwmCpuBoard`，另有编码限位、速度、目标接近及停止事件。PWM函数已通过类型信息/虚表关联并定位实际代码，详见下文。
5. **镜头模型与补偿**：`LensDB`、`LensAFProperties`、`LensFocusProperties`、`MsbLensController`、`GenericMsb1Lens/GenericMsb2Lens`。`FocusAdjustBacklashCompensator`在调焦方向跨过正负方向时加减补偿量；这条是调焦事件路径，不据此宣称每个自动对焦策略都调用它。存在FocusTrimController、AFRecomposeEventHandler、FocusStackingCalculatorSimple；各自完整公式未审计。
6. **后背控制面**：IQ4 User包含RemoteFocus、AutoFocusMode/Drive/ReleasePriority、FocusTrim、FocusEncoderPosition及FocusStacking事件。这里仅核对名字/文件偏移；未闭合具体传输命令与XF状态机调用图。

原厂手册独立说明Honeybee平台使用专用CMOS和处理器；HAP-2是对低光/低反差性能的硬件改进。因此普通XF AF不能当成直接处理IQ4的151MP Live View做反差对焦。

## 已解读到具体指令的行为

| 位置（仅适用本次精确XF二进制） | 行为与限制 |
| --- | --- |
| 0x08037f9e–0x08037fe2 | 电机请求将输入限制在-1000到+1000，并写入受同步保护的请求状态；并非直接输出RPM。 |
| 0x08038c04–0x08038c4e | PWM周期配置，经硬件抽象接口按0x16=0、0x1a=周期量、0x16=1的顺序更新。这些是接口索引，未证明对应板级寄存器/电压。 |
| 0x08038c4e–0x08038d2a | 已设置周期才接受驱动量；0清除两个方向通道，正负驱动分别选择0x1b/0x1c，按abs(input)/1000×period换算。越界进入错误报告并返回失败。1000是千分比满量程，不是每秒转数。 |
| 0x0803fae4–0x0803fb94 | Recovery策略读取两份测量记录，按有效性、方向/位置关系决定接受目标；对应“改变方向需要两个有效目标”的日志分支。尚未完整命名所有记录字段及有效性枚举。 |
| 0x0803fb94–0x0803fc5a | Recovery搜索有0/1/2阶段、运动状态检查及正反方向请求。存在900常量，但不能将其解释成所有镜头正常AF统一只开90%。 |
| 0x08055168–0x080551f8 | FocusAdjust补偿读取当前/上次有符号请求，方向切换时加减由镜头属性计算的量，更新记忆并发布补偿后的请求。 |

电机线程有“runtime exceed 1ms”诊断，这证明存在该预算告警，不证明每台镜头恒定1kHz闭环，也不提供实际耗时。

## 原厂已有诊断能力

`AFLogger`包含MotorStart/Stop、EncoderRead、Target、AFProcessing、AFResult、AFResultAge、EncoderSpeed、EncoderChange和限位事件。另有VCD格式的时间尺度1us及PWM、目标、编码器等输出字符串。证明代码含这些日志设施，不代表已找到可用用户开关、传输出口或设备日志内容。

若继续优化，应先测量：AF曝光/读出等待、离焦计算、运动/稳定时间、失焦恢复次数，以及测量结果年龄。然后区分暗处测量慢、低反差不确定、机械运动慢或策略来回搜索。没有依据直接增大PWM、取消二次确认或删除回差补偿；这些改动可能增加过冲/误判，且当前没有XF机身补丁构建与恢复验收。

## 复现与边界

在项目根目录，用装有Capstone、Unicorn的Python运行：

```sh
build/native-audit-env/bin/python analysis/firmware/xf_focus_152/probe.py --verify-native
```

默认读取本地固定SHA的原厂包。也可用`--fwp`指定同一原件、`--output`另存结果。部分macOS环境需要允许Unicorn本地JIT。探针不装模块、不挂设备、不改生产清单；未改固件，因此未重复执行无关全项目构建。

下一步尚缺：AF主要算法函数完整边界及数学还原、各镜头真实驱动路径、原厂日志的安全读取出口、实机时序，以及XF机身固件的可验证构建/回装路径。不能把本轮模块解读称为已完成AF加速。

## 原厂参考

- [XF IQ4手册：Honeybee、Focus Trim、AFr及Focus Stack](https://www.phaseone.com/wp-content/uploads/2022/01/XF_Manual_Book_IQ4_2022_Interactive.pdf)
- [HAP-2硬件版本辨识及兼容范围](https://www.phaseone.com/wp-content/uploads/2021/12/HAP-2_Release_Note_FAQ1.pdf)
- [Capture One对XF/IQ远程调焦的支持](https://support.captureone.com/hc/en-us/articles/360002565998-Adjusting-focus-on-Phase-One-XF-IQ-system-camera-and-certain-Sony-cameras)
