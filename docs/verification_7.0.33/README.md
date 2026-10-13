# IQ4 7.0.33 验证记录

2026-10-13。修正持续待命遗漏原厂最终Ready检查，以及请求被明确拒绝后未清退、重试的问题。首要设备验收是冷启动后第一次机械快门即拍到有效照片；没有相机连接、安装或拍摄发生在本次构建中。

| 层级 | 实际结果 |
| --- | --- |
| 静态 | 122 hooks，1249原件窗口；2378 FDE、235 LSDA、27264 CFI操作及423不可变区域通过检查。 |
| 主机 | 45组正式回归、61项发布工具检查、8项AArch64桥接ABI检查通过。 |
| 构建 | 同一macOS arm64源码根、两个新输出目录各编译184对象，逐对象、User和FWP一致。不是新克隆或Linux验证。 |
| 设备 | 7.0.33尚未安装验收。此前用户首拍失败报告保留精确版本未知的限制。 |

- [SOURCE_BUILD.json](SOURCE_BUILD.json)、[REPRODUCIBILITY.json](REPRODUCIBILITY.json)：实际源构建与产物身份。
- [CHECKS.json](CHECKS.json)、[ORIGINAL_PIN_CHECK.json](ORIGINAL_PIN_CHECK.json)：原件与链接检查；未降低原字节要求。
- [CURRENT_HOST_TESTS.json](CURRENT_HOST_TESTS.json)：全部正式主机组及其源文件绑定。
- [ADDITIONAL_HOST_CHECKS.json](ADDITIONAL_HOST_CHECKS.json)：工具检查与当前汇编桥接在Unicorn中的8项ABI用例。原厂设备服务是替身，不证明传感器或同步线时序。
- [PREVIOUS_DEVICE_REPORT.json](PREVIOUS_DEVICE_REPORT.json)：首次只进入十秒流程、第二次红三角、之后可拍且Always On仍勾选。前一次交付7.0.32，但安装版本和哈希没有独立确认。
- [FINAL_VERIFICATION.json](FINAL_VERIFICATION.json)：本次构建、源码与正式主机证据的归集身份。

原厂拒绝后phase4必须等原请求清理、通知排空、原厂恢复Ready后才能重试；已接纳的phase2/3不能被改成拒绝。测试还覆盖Original取消、错误线程/DTO、旧RAW/Done通知、原厂追加Black Ref阶段仍被委托处理。桥接检查验证原日志整数/向量参数、调用者栈、SP/LR保留。

确定的软件缺口不等于已确定设备故障原因。首次有效出片、第二张有效、长时间待命、热量、耗电及退出仍需实测；先消耗两次触发后可拍不算首拍通过。

[首拍证据与排除项](../../analysis/firmware/low_latency_preparation_96/COLD_START_REJECTION_7033.md) · [测试与恢复](../RELEASE_7.0.33.md)
