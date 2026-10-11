# IQ4 7.0.24 诊断验证

本版修复透视状态显示，未修改俯仰来源或像素变换。上一交付版的实机未拉正反馈见 [用户观察](PREVIOUS_DEVICE_REPORT.json)；设备版本/哈希没有再次读回，未取得卡上的 JPEG 独立检查。

- [34组主机检查](CURRENT_HOST_TESTS.json) 全部通过。新增检查覆盖 capture=0 与 live=8.7° 的区别、之后移动相机不改拍摄角度、未知角度不冒充零、零俯仰成功保存与实际重采样的状态区分。
- [两次完整构建](FINAL_VERIFICATION.json) 各174对象、101 hooks，逐对象/User/FWP一致；[原件检查](ORIGINAL_PIN_CHECK.json) 1045个窗口通过。
- [原厂元数据指令模拟](NATIVE_CAPTURE_METADATA.json)、[左侧入口模拟](NATIVE_LEFT_SHORTCUT.json) 和 [实际入口指令窗口](LINKED_SHORTCUT_PINS.json) 对本版 User 通过。传感器输入和操作系统/菜单服务为显式主机边界。

构建属于同一源码根两个全新输出目录，不代表独立克隆或硬件验收。当前相机未由本任务连接、写入或测试。下一步需要实际新拍后的“上张JPEG”和“拍摄俯仰角”，以区分零角度、未启用、无收据与非零角度重采样；这仍不等于卡上像素已独立核验。

[版本说明](../RELEASE_7.0.24.md) · [安装与恢复](../../deploy/iq4_7.0.24/README.md)
