# IQ4 7.0.9 验证记录

本版新增24MP原厂小倍率JPEG。构建归集记录属于静态分析、主机测试和源码构建；agent没有连接相机。交付后用户报告24MP能跑，提供总计9.781秒的读数，另存[设备反馈](DEVICE_TIMING_USER_REPORT.json)。这项反馈不改写构建时的固定收据，完整图像、稳定性与恢复验收仍待完成。

| 检查 | 本轮结果与记录 |
| --- | --- |
| 完整源码构建 | 开发与默认两个全新输出目录，各170对象、86连接点、7项构建检查通过，逐对象/User/FWP相同。[源码构建](SOURCE_BUILD.json)、[复现](REPRODUCIBILITY.json)。只有一个源码根，不宣称独立克隆或Linux验证。 |
| 当前主机回归 | [23组通过](CURRENT_HOST_TESTS.json)，包括新24MP一次ROI、非整数反算完成矩形、旋转、OOM、租用结束后通知、失败保RAW和11个保存场景；替身没有执行原厂RAW算法。 |
| 导航与构建工具 | [57项通过](BUILD_TOOL_TESTS.json)，绑定本次实际工具与模块地图输入。 |
| 小倍率原厂接口 | [61项精确指令、15窗口/1704字节](NATIVE_24MP_CHECKS.json)，来自匹配SHA-256的原厂User；说明及可重跑检查在[原件研究](../../analysis/firmware/jpeg_24_native_81/README.md)。 |
| 既有原厂接线 | [16接口、123窗口/15836字节](NATIVE_8K_CHECKS.json)，请求、来源、工作区与计时检查通过，连接后原字节与本版User绑定。 |
| 原厂资源与计时ABI | [114项资源检查](NATIVE_8K_RESOURCES.json)；[实际AArch64计时桥检查](PROFILE_ABI.json)、[隔离源码编译收据](PROFILE_ABI_BUILD.json)。内存预估不等于实测峰值。 |
| 源码与原件身份 | [实际预处理闭包](SOURCE_LOCK.json)、[编译清单](COMPILE.json)、[原指令检查](ORIGINAL_PIN_CHECK.json)、[构建检查](CHECKS.json)。 |

[FINAL_VERIFICATION.json](FINAL_VERIFICATION.json)是构建归集工具生成的固定收据。[ADDITIONAL_VERIFICATION.json](ADDITIONAL_VERIFICATION.json)另绑定新增原件检查、工具测试与最终安装物，明确当前检查范围和待实机项目；不改写旧版本证据。

FWP：14,327,620字节，SHA-256 `369bb5be8935c3efcff6363b5e84c173ec2392898a15da1bda67660fcfdb5954`。User：14,326,552字节，SHA-256 `3bcf2191b09a81b4320a4d6b5028a5edfc5bdb72b9837fea94736edbd01b33ec`。

下一步应确认真实JPEG像素与方向、计时来源24MP和成功1块、连续保存、正常关机、JPEG Only失败保RAW、双卡、回放/重启与Black Ref。[首测步骤](../RELEASE_7.0.9.md) · [安装、禁用与恢复](../../deploy/iq4_7.0.9/README.md)。
