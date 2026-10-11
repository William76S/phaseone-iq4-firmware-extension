# IQ4 7.0.21 验证

[用户反馈](DEVICE_USER_REPORT.json)：7.0.20交付后的左侧LV照片仍只有WB与Auto，没有透视开关。照片不能独立确认版本/hash，右侧状态也未在本图确认。

- [旧版负对照](PREVIOUS_LEFT_REJECTION.json)：执行原厂IconButton构造前缀生成对象，然后执行7.0.20实际AArch64包装器和适配器；原厂append执行，新增入口被类型检查拒绝。
- [最终固件模拟](NATIVE_LEFT_SHORTCUT.json)：同样方法执行7.0.21。原厂按钮VT为`0xb86a10`，其`+0xa0`指向VT `0xb848f0`图标，图标`+0x80`为资源。新版成功追加150×80控件，使用原资源建立蓝点/长按角标，重复调用不重复插入。调用者LV栈槽也实际执行。
- 模拟器不运行完整系统：分配器、父子挂载、菜单树事件及外层LV/manager/stack为受控边界。没有LCD、真实触摸、Auto实机布局或完整设备生命周期验收。
- [最终运行时窗口](LINKED_SHORTCUT_PINS.json)：17个通用快捷窗口、19个透视窗口通过；共[1041个原件窗口](ORIGINAL_PIN_CHECK.json)。新增两个构造窗口未跳过检查。
- [33组正式主机回归](CURRENT_HOST_TESTS.json)、[57个工具测试](TOOLS_TESTS.json)通过。快捷入口用例覆盖左右不同类型、资源层级、错误图标/空资源拒绝、蓝点、长按、最大布局高度及清理。
- [两次完整构建](SOURCE_BUILD.json)各174对象、101 hooks，User/FWP逐字节一致。[最终身份](FINAL_VERIFICATION.json)。

本轮未连接或写入相机。7.0.21仍需设备确认左侧建筑图标、Auto标尺布局、短按开关及长按焦距菜单。
