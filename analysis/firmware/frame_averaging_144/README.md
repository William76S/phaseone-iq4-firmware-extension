# IQ4 原厂 Frame Averaging 的实现原理

2026-10-24，只读研究。当前扩展固件仍为7.5.19；本次没有修改生产代码、构建新固件、
连接相机或拍摄测试。输入为固定原厂P1Linux6.03.21，SHA256：
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。

## 已确认的主要结论

原厂采用传感器RAW采集与FPGA／PL帧累计通路。CPU负责设置、状态机、同步、停止和结果管理；
高速像素累计具有专用DMA及寄存器接口。它不会先把每帧显影为JPEG再用CPU叠加。
循环后统一取得压缩结果和预览，再由外层CaptureManager发布。

```mermaid
flowchart LR
    A[界面参数与CPU状态机] --> B[电子快门连续RAW采集]
    B --> C[PL帧累计与循环DMA缓冲]
    C --> D[归一化与原厂校准/压缩路径]
    D --> E[一份最终IIQ结果与预览]
```

该图是软件能证明的高层数据流，不宣称已经还原FPGA内部每个校准模块的准确先后位置。

## 怎样平均、为何不随帧数变亮

普通同曝光平均可概念化为同一像素位置的`(R1+...+RN)/N`。
原厂`Do Frame Averaging Capture`在`0x79b2d8`，由`0x79c52c`调用。
其中确实绑定帧平均读写DMA、设置目标帧数与倍率，并读取硬件实际累计帧数。

已核对的字段包括：

- `FRAME_AVERAGING_CTRL_NUM_OF_FRAMES`、`FRAME_AVERAGING_STATUS_ACC_FRAMES`。
- `FRAME_AVERAGING_CTRL_REQUEST_STOP`及独立的帧平均中断。
- `DMA_FRAME_AVERAGING_RD/WR`。
- `FRAME_AVERAGING_MULT_CONST_VALUE`。

普通倒数分支令`Q=2^26`，计算`M=min(Q-1, floor((Q-1)/N+1))`，通过26位字段将
接近`1/N`的系数交给PL。结束时读取实际帧数并记录`Divisor=Q/M`；提前Stop会重算。
26位表示系数宽度，不是传感器ADC、保存RAW或内部累加器的位深。

还有带四倍系数及数字/黑增益联动的特殊路径，以及另一种积分切片mode2。
因此上述均值公式用于理解普通行为，不等于所有格式的逐位数学规范。
这些分支和未解决的格式含义见[累计证据](accumulation/README.md)。

帧平均降低独立随机噪声的理论标准差约为`1/sqrt(N)`：4帧为1/2、16帧为1/4、64帧为1/8。
这是统计模型，不是本次IQ4实测。固定图样噪声、相关噪声、温漂及已剪裁的高光不按此规律消失。
它不会自动获得更多空间像素；运动在时间上被平均，不能据此认为存在位移配准或运动补偿。

## 时间、连续性与状态机

原厂四个状态为Idle、Setup、Capture、Restore。

1. 启动前检查Ready及帧数大于1，保存快门模式、单帧曝光和TechCamES选择。
2. 设置快门模式2、启用ES、清当前帧数及Stop/Abort，并切入原厂平均mode1。
3. 准备完成后发一次GlobalRemote请求；CaptureManager在专用函数内运行多帧采集循环。
4. 完成或取消后退出该模式，走原厂恢复计时再还原保存的设置。500ms恢复定时不等于每帧间隔。

`0x7a0054`的计划算法为：

```
FrameTimeMs = floor(max(单帧曝光us, 预计最短周期us) / 1000)
帧数 = floor(目标总时长ms / FrameTimeMs)
HasGap = 单帧曝光us < 预计最短周期us
```

最短周期来自传感器接口，受传感器模式、压缩、ISO等参数影响。原厂还会根据曝光时长
在两种传感器压缩设置之间选择并重新估计，而文件压缩另行设置。
不能用`1/快门秒数`推断完整RAW帧率，也不能把Total Time等同于单张曝光时间。

[官方XT手册54–55页](https://www.phaseone.com/wp-content/uploads/2022/01/XT_Manual_Book_IQ4_2022_Interactive.pdf#page=54)
说明一组生成一个IIQ，支持提前停止保存或中止，并在IPTC Description记录帧平均及总时间。
但其Gap段落前后表述矛盾；关于比较方向，本研究采用原厂代码的严格条件。
实际曝光空隙和完成总耗时仍需设备时间戳，不能将计划值冒充实测。

## 黑参考及旧记录纠错

这次独立检查构造器和类型信息发现：此前`capture_input_123`与`delay_tools_cancel_107`
部分模拟标签将`Settings+0x828`写成BlackControl。实际它是**ShutterMode**，真正BlackControl
位于`Settings+0xf28`。旧测试仍证明数值被保存/恢复，但不能证明它是黑参考设置。

原厂FA Setup不在该处修改BlackControl。FA仍调用独立的原厂黑参考有效性判断，必要时
为外层计划追加阶段；`FrameAveragingUseNormalBlackCalibration`默认开启时，黑参考阶段
采用普通流程。不能说每个亮帧都拍一张dark，也不能说任何设置下固定只拍一次dark。
此纠错涉及旧分析标注；本次没有发现或修改由此导致的生产固件黑参考写入。

此前C1／12pin在FA页只拍单帧的问题属于**请求入口**：普通RemoteCapture不等于启动FA序列。
现有扩展将有效且尚未运行的FA工具请求送入原厂StartFromIqp；原厂完成后续状态机与累计。
记住帧数并不等于关闭工具后主界面仍保持FA。已运行期间的请求透传保护不应描述为
“UI每帧都重新发送一个普通快门请求”。

## 验证范围

已复跑：

- `python3 analysis/firmware/frame_averaging_144/sequence/check_sequence.py`：22个原件窗口。
- `python3 analysis/firmware/frame_averaging_144/accumulation/check.py`：17个寄存器字段、11个指令窗口。
- `python3 analysis/firmware/capture_input_123/check_native.py --check`：现有20个连接窗口保持。

未确认：FPGA内部RTL、累计缓冲精确打包/位宽、所有RAW格式下最终IIQ位深、实测帧间隔、
噪声收益与功耗。当前证据无需新固件即可复查；如进一步验证输出位深或噪声，需要已知
拍摄配置的原始IIQ样本或更完整的输出元数据链。
