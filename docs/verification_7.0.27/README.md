# IQ4 7.0.27 验证

本版新增外部机械快门待命模式。**未连接、刷写或验收相机。**

- [37组正式主机检查](CURRENT_HOST_TESTS.json)全部通过；新增原厂菜单代理、有限快照等待、普通事务准入、正向RAW入队与Done收据、重新待命、取消竞争、关机延期与信号确认。原有JPEG、遮罩、白平衡、RAW/Black Ref分类和合成用例通过。
- [7项AArch64桥接仿真](STANDBY_BRIDGE_ABI.json)重新汇编当前源码，检查参数、实际栈帧、返回地址和关机延期分支。硬件、OS和原厂服务为替身。
- [61项发布与导航工具检查](TOOLS_TESTS.json)通过。新增导航入口的预期列表已更新，原厂身份、对象集合和发布约束没有放宽。
- [双构建](SOURCE_BUILD.json)各176对象、114 hooks，逐对象、User、FWP相同；[1134个最终原指令窗口](ORIGINAL_PIN_CHECK.json)通过。开发与默认构建在同一macOS源码根、两个输出目录，不是独立克隆、Linux或设备验收。

原厂研究覆盖IQ3准备/触发/重准备及IQ4真实同步等待、Black Ref、取消和关机。原厂像素处理、卡写入、真实sync电气时序和温度行为没有在主机替身上执行。主机验证不能证明后背已实现零延迟，首次触发、间隔触发、读出后重准备、取消、Black Ref和关机仍需用户在精确包上测试。

[源码模块](../../tools/firmware/low_latency_preparation_96/README.md) · [本版说明](../RELEASE_7.0.27.md) · [安装与恢复](../../deploy/iq4_7.0.27/README.md)
