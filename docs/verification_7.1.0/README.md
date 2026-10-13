# IQ4 7.1 验证记录

2026-10-13。7.1沿用7.0.34功能源码，更新版本与日期后重新完整构建，未新增相机实测。保留首次待命准入读取原厂未初始化通知缓存问题的修复。更改后的条件检查当前LV/XT请求DTO与初始化的正在拍摄状态，保留最终Ready、拒绝恢复、RAW和Black Ref流程。本轮未连接、刷写或操作相机。

| 层级 | 实际结果 |
| --- | --- |
| 静态 | 122 hooks、1254原件窗口通过；新增五个DTO构造、读取和分发窗口，未降低原字节要求。 |
| 主机 | 45组正式回归、61项发布工具检查、8项AArch64桥接ABI检查通过。 |
| 原厂指令模拟 | 构造函数八例中，正在拍摄标志均初始化为0，96字节通知缓存均保持00/01/a5/ff初值。OS及事件服务为明确替身。 |
| 负对照 | 同一非零缓存及服务事件下，当前条件发出1次准备请求；仅恢复旧缓存条件则保持0次。不是运行旧固件二进制。 |
| 构建 | 同一macOS arm64源码根的两个新输出目录，各完整编译184对象；逐对象/User/FWP一致。不证明独立克隆或Linux构建。 |
| 设备 | 7.1尚未实机验收；此前版本首次只进入十秒流程的报告仍是失败，不能用第三次以后能拍替代。 |

- [SOURCE_BUILD.json](SOURCE_BUILD.json)、[REPRODUCIBILITY.json](REPRODUCIBILITY.json)：完整构建及产物身份。
- [CHECKS.json](CHECKS.json)、[ORIGINAL_PIN_CHECK.json](ORIGINAL_PIN_CHECK.json)：原件与链接检查。
- [CURRENT_HOST_TESTS.json](CURRENT_HOST_TESTS.json)：正式主机用例与源码绑定。
- [ADDITIONAL_HOST_CHECKS.json](ADDITIONAL_HOST_CHECKS.json)：本次61项发布工具检查；桥接与原厂构造函数模拟链接上一版证据，相关源码未改。
- [原厂构造函数模拟](../../analysis/firmware/low_latency_preparation_96/COLD_CONSTRUCTOR_EMULATION.json)、[可复现新旧条件对照](../../analysis/firmware/low_latency_preparation_96/COLD_GATE_NEGATIVE_CONTROL.json)：原件和当前源码哈希、服务边界与结果。
- [PREVIOUS_DEVICE_REPORT.json](../verification_7.0.34/PREVIOUS_DEVICE_REPORT.json)：7.0.33交付后的失败反馈；具体安装版本和哈希未独立确认。
- [FINAL_VERIFICATION.json](FINAL_VERIFICATION.json)：构建、源码和正式主机证据归集身份。

普通RemoteCapture不会填入该通知缓存，因此这个确定的软件错误尚不能解释全部实机现象。首次有效出片、第二张、长时间等待、温度、耗电和退出仍需设备测试。持续LV与同次机械曝光并行未实现；读出和所需Black Ref仍有忙窗口。

[原件审查与复现方法](../../analysis/firmware/low_latency_preparation_96/COLD_ADMISSION_CACHE_7034.md) · [安装测试与恢复](../RELEASE_7.1.md)
