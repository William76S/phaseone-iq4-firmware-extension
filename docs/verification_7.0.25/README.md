# IQ4 7.0.25 验证

本版只修正Dual EXP扩展的长曝光范围判断；不存在本版实机结果。

- [34组正式主机检查](CURRENT_HOST_TESTS.json)通过，Dual EXP包含141项：有效0.8秒初始帧从+3EV调至+5EV保持不变、第二帧超过1秒、允许1秒的原厂初始边界、真正收紧的长曝光边界、Bulb端点、读出限制、按键及失败路径。
- [旧源码负对照](DUAL_NEGATIVE_CONTROL.json)：旧实现编译通过，但在新的行为回归中断言失败；不是用编译错误冒充行为失败。
- [57项工具检查](TOOLS_TESTS.json)通过。
- [双构建](FINAL_VERIFICATION.json)与[复现记录](REPRODUCIBILITY.json)：两次各174对象、101 hooks，逐对象/User/FWP相同。[原件窗口](ORIGINAL_PIN_CHECK.json)继续严格核对。
- [原厂采集窗口保留](NATIVE_CAPTURE_PRESERVATION.json)：最终User的原厂时间函数、快门表、模式设置及两种传感器乘法/初始帧限制窗口与原件逐字节相同。只证明列出的静态窗口，不替代真实采集。
- 原厂秒数/量化的主机指令执行结果见[原厂检查](NATIVE_DUAL_LIMITS.json)，输入绑定原厂User哈希。特殊负端点只用于原厂配置，不当作普通秒数查询；原厂配置未写回。

构建来自同一源码根两个全新输出目录；不代表独立克隆、Linux验证或硬件验收。UI和范围测试中的相机对象是主机替身；原厂指令执行也没有驱动真实传感器。7.0.24的用户JPEG拉正成功反馈仍属[此前版本](../verification_7.0.24/DEVICE_USER_REPORT.json)，不转记为本版验收。

[版本说明](../RELEASE_7.0.25.md) · [安装与恢复](../../deploy/iq4_7.0.25/README.md)
