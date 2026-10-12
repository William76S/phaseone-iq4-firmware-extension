# 7.0.31验证记录

两次完整源码构建各182对象，逐对象/User/FWP一致；119 hooks、1230原件窗口通过。44组正式主机回归（含41项快门边沿用例）及61项工具检查通过。本版未连接或操作相机，实机验收待完成。

- `SOURCE_BUILD.json`与`FINAL_VERIFICATION.json`：两个完整源码输出的182对象及最终安装物身份一致。
- `ORIGINAL_PIN_CHECK.json`：1230窗口，119 hooks；新增主页绑定窗口，未降低原字节要求。
- `CURRENT_HOST_TESTS.json`：44组；新增standby_shutter正式用例覆盖主页/LV、模式切换、缺失抬起、无关按钮和录像交互。
- `TOOL_TESTS.txt`：61项工具检查。
- `PREVIOUS_DEVICE_USER_REPORT.json`：7.0.30失败反馈，不是本版验收。
- `STANDBY_LINK_CHECK.json`与`SHUTTER_STATIC.json`：最终User和入口字节检查，原件依据及主机边界；不是设备执行。

[输入实现](../../tools/firmware/f4_shutter_control_64/STANDBY_INPUT_7031.md)与[兼容审查](../../analysis/firmware/low_latency_preparation_96/IQ4_COMPATIBILITY_REVIEW_7031.md)分开记录静态、主机和设备反馈。银色背键完整分派、IQP与待命混用、机械同步持续性、热量和实际退出仍未验收。

FWP SHA-256：`aa041b72107298ce258f445e096aca6aa884d5e5fb99eab53c877375fc0c1721`。 [测试步骤](../RELEASE_7.0.31.md)
