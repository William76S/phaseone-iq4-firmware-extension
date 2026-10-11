# IQ4 7.0.22 验证

本版仅补充105mm焦距，并把焦距选项数量改为从数组推导。

- [用户反馈](DEVICE_USER_REPORT.json)：7.0.21交付后反馈只能预览、没有修改，且无105mm。当前实现本来就没有LV或JPEG像素校正；不能把这一反馈写成完整功能验收。
- [33组正式主机用例](CURRENT_HOST_TESTS.json)全部通过，菜单用例明确检查105mm的标签、选中回调和焦距值。
- [最终User模拟](NATIVE_LEFT_SHORTCUT.json)通过原厂构造前缀及实际包装器、类型/资源读取、追加与重复创建保护。事件、外层对象及挂载等主机边界见JSON；不是LCD或物理输入测试。
- [运行时窗口](LINKED_SHORTCUT_PINS.json)17个快捷窗口、19个透视窗口通过；整体[1041个原件窗口](ORIGINAL_PIN_CHECK.json)通过。
- [完整构建](SOURCE_BUILD.json)两次各174对象、101 hooks，User/FWP逐字节一致。[身份](FINAL_VERIFICATION.json)。本轮未修改构建工具，因此未重复其单元测试。

没有设备连接或写入，105mm实机显示和选择尚待确认。没有增加JPEG或LV透视重采样。
