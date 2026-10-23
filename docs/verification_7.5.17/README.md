# 7.5.17 验证

207个对象双构建一致；相对7.5.16仅菜单、LUT导入/恢复、防闪烁状态三个对象改变，其余204对象不变。179 hooks和1669原件窗口通过。75组、310次主机场景和61项工具检查通过。

- CURRENT_HOST_TESTS.json：完整正式回归，含新增LUT恢复与UI队列测试。
- LUT_PERSISTENCE_REVIEW.json：6个恢复场景、40个文件系统故障场景及ASan/UBSan结果。
- LUT_UI_REVIEW.json：原厂UI通知链、队列隔离、可见行/滚动范围和ASan/UBSan结果。
- ORIGINAL_PIN_CHECK.json：实际User中的原字节与已登记分支。

没有连接或刷写相机；真实断电恢复、触屏和长期使用仍待设备验收。不会将主机进程重启称为相机实测。
