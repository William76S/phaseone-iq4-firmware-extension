# IQ4 7.1.2 验证记录

2026-10-14。本版保留 Always On 首次自动退出的原因及具体检查字段，用于定位持续待命故障。**不是已验收的故障修复。** 本轮没有连接、刷写或操作相机。

| 层级 | 实际结果 |
| --- | --- |
| 用户反馈 | 前次7.1.1交付后首次单次触发能拍；稍后退出到Original，只开启而不拍也能复现。请求／准备1/0、RAW／完成0/1，清理后当前准入恢复正常，现有读数不足以归因。 |
| 原厂指令执行 | plan→body→wait在两种VirtualReady状态均得到现有守卫所需的参数；五项等待结果用例通过。OS／硬件服务为模拟，不能证明实机就绪。 |
| 主机回归 | 45组正式用例、61项工具检查、8项待命桥接ABI、6项观测桥接ABI及原厂描述符初始化回归通过。新增停止原因首次保留、并发诊断丢失、后续清理和重新开启测试。 |
| 构建 | 同一macOS arm64源码根两个独立输出目录，各完整编译184对象；逐对象、User和FWP完全一致。122 hooks、1256原件窗口检查通过。 |
| 设备 | 7.1.2未验收；自动退出的首个取消来源仍待机内读数。持续LV待命、无限时物理同步和独立启动失败恢复仍未证明。 |

[构建身份](SOURCE_BUILD.json) · [静态检查](CHECKS.json) · [正式主机回归](CURRENT_HOST_TESTS.json) · [额外检查](ADDITIONAL_HOST_CHECKS.json) · [全部归集身份](FINAL_VERIFICATION.json)

[原厂指令链](../../analysis/firmware/low_latency_preparation_96/CAPTURE_WAIT_CHAIN_712.md) · [用户反馈](../../analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_711.json) · [安装与两项读数](../RELEASE_7.1.2.md)

本版没有放宽准入、更改原厂等待或电源计时，也没有改变RAW和Black Ref。独立输出目录的复建不等于独立克隆、Linux平台或相机验收。
