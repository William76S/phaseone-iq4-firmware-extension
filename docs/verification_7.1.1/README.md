# IQ4 7.1.1 验证记录

2026-10-14。本版修正普通传感器模式准入，以及原厂可变XTrig字段的运行时检查。本轮没有连接、刷写或操作相机。

| 层级 | 实际结果 |
| --- | --- |
| 用户设备反馈 | 7.1始终空闲、RAW模式不支持、请求／准备0/0；没有自动准备。其他观测不可用。首次和空闲后单次触发失败。 |
| 静态／原厂指令执行 | 原厂格式表的五种RAW格式映射到普通模式0/1/2。原厂启动初始化确实改写XTrig描述符12字节，旧检查必然拒绝。原代码和不可变字段仍严格检查。 |
| 主机 | 45组正式回归、61项发布工具检查、8项待命桥接ABI及6项观测桥接ABI通过；0/1/2请求→模拟65秒等待→RAW/Done→重准备；未知模式和错误对象拒绝。 |
| 构建 | 同一macOS arm64源码根的两个新输出目录，各完整编译184对象，逐对象/User/FWP一致；122 hooks、1256原件窗口通过。 |
| 设备 | 7.1.1未测试。无法由主机模拟证明物理同步、持续就绪、温度、耗电或一分钟后的实际行为。 |

[完整构建](SOURCE_BUILD.json) · [静态检查](CHECKS.json) · [正式主机回归](CURRENT_HOST_TESTS.json) · [额外检查](ADDITIONAL_HOST_CHECKS.json) · [归集身份](FINAL_VERIFICATION.json)

[原厂模式证据与复现](../../analysis/firmware/low_latency_preparation_96/SENSOR_MODE_ADMISSION_711.md) · [设备原话读数](../../analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_71.json) · [XTrig初始化回归源码](../../tools/firmware/standby_trace_99/test_pins.py) · [安装与验收](../RELEASE_7.1.1.md)

不改变RAW格式、像素处理、Black Ref计划、热保护或电源计时。识别的60000ms原厂定时器属于日志写卡，不能据此宣称相机有固定一分钟的强制休眠。
