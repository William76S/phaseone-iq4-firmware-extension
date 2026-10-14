# IQ4 7.1.4 验证记录

2026-10-14。修正 Original 旧待命事务清理与 Always On 等待秒数显示，未连接相机。

| 层级 | 结果 |
| --- | --- |
| 源码构建 | 两个输出目录各185对象，逐对象/User/FWP相同；123 hooks、1272原件窗口通过。 |
| 正式主机 | 46组通过；含18种退出清理组合、原厂Ready/请求清零门控、两种确定性阶段交错及等待显示回归。 |
| 补充 | 61项工具检查；12组原件显示窗口检查、4种编译后AArch64计时适配器执行；旧清理条件负对照失败。 |
| 待设备 | Original冷启动与从Always On退出分别确认；Always On计时、同步出片、实际长曝光/Black Ref/取消和关机。 |

[完整身份](FINAL_VERIFICATION.json) · [源码构建](SOURCE_BUILD.json) · [正式回归](CURRENT_HOST_TESTS.json) · [清理缺陷及负对照](ORIGINAL_CLEANUP.json) · [显示原件证据](TIMER_NATIVE.json) · [补充检查](ADDITIONAL_HOST_CHECKS.json) · [测试步骤](../RELEASE_7.1.4.md)

清理缺陷已离线复现，不等于证明全部Original现场异常的原因。显示修复范围是原厂反复秒数覆盖层，不能用软件回执证明电气同步时刻。XQD格式化暂缓。
