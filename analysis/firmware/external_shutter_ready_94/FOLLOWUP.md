# 持续待命调查的后续修正

2026-10-12。原阶段 JSON 和指令证据保持原身份；解释以此处的后续调查为准。

`SENSOR_READY.md` 将 CaptureManager `+0xdb0` 的 SyncEvent 解释为外部同步，这一点不准确。新的生产者/消费者追踪确认，阶段 8 等待的是 PrepareForBlack 的应答，不是可以直接改成无限等待的 PC 快门同步接口。

实际候选外部等待、原厂触发设置、取消后的拍摄 FSM 复位，以及用户最新菜单要求见[第二轮调查](../low_latency_preparation_96/README.md)。当前生产固件仍未接入持续待命；不得依据旧的事件解释部署修改。
