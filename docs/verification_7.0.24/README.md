# IQ4 7.0.24 验证与设备反馈

用户最新确认7.0.24已解决JPEG拉正问题，单独记录于[当前设备反馈](DEVICE_USER_REPORT.json)。此前失败观察仍保留于[历史反馈](PREVIOUS_DEVICE_REPORT.json)。设备包哈希及卡上JPEG未独立核验。本版修复透视状态显示，未修改俯仰来源或像素变换；不由成功反馈倒推此前故障的具体原因。

- [34组主机检查](CURRENT_HOST_TESTS.json) 全部通过。新增检查覆盖 capture=0 与 live=8.7° 的区别、之后移动相机不改拍摄角度、未知角度不冒充零、零俯仰成功保存与实际重采样的状态区分。
- [两次完整构建](FINAL_VERIFICATION.json) 各174对象、101 hooks，逐对象/User/FWP一致；[原件检查](ORIGINAL_PIN_CHECK.json) 1045个窗口通过。
- [原厂元数据指令模拟](NATIVE_CAPTURE_METADATA.json)、[左侧入口模拟](NATIVE_LEFT_SHORTCUT.json) 和 [实际入口指令窗口](LINKED_SHORTCUT_PINS.json) 对本版 User 通过。传感器输入和操作系统/菜单服务为显式主机边界。

构建属于同一源码根两个全新输出目录，不代表独立克隆或硬件验收。设备由用户测试，用户确认拉正成功；本任务没有直接连接或写入相机。剩余参数、存储组合、画质与长期稳定性仍需分别验收。此次反馈更新不改变已冻结的构建记录或二进制哈希。

[版本说明](../RELEASE_7.0.24.md) · [安装与恢复](../../deploy/iq4_7.0.24/README.md)
