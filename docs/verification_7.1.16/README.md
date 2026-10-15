# 7.1.16验证范围

[7.1.15用户反馈](../../analysis/firmware/standby_entry_109/DEVICE_REPORT_7.1.15.json)确认上版三项界面问题正常，新增三项待命兼容性问题。本版未连接或刷写相机。

- [完整源码构建](SOURCE_BUILD.json)：195对象两次完整源码构建逐对象、User、FWP一致；同一macOS源码根，两个新输出目录。
- [原件检查](ORIGINAL_PIN_CHECK.json)：157 hooks、1572原件窗口通过。
- [正式主机用例](CURRENT_HOST_TESTS.json)：56组通过；包括新增48组工具入口组合、61项快门分支、原有待命生命周期与RAW/Black Ref退场测试。
- [附加证据](ADDITIONAL_HOST_CHECKS.json)：61项构建工具测试、11项关机适配器ABI及11组／17次原厂关机执行；最终运行期10组182窗口全部接受。

## 实际修复边界

[工具入口](../../analysis/firmware/standby_entry_109/README.md)在原厂Dual OnShow改变传感器模式之前拒绝，使用现有Show hook；警告只在验证过的UI队列绘制，失败也不放行工具。中文／英文、重复点击、短按返回、LV暂停、卡未初始化、原版恢复、Black Ref／未知页及异常已覆盖。

[LV输入](../../analysis/firmware/standby_lv_input_109/README.md)拦截Always On选择下的普通触屏和XT拍照及对应松开事件，保留既有录像控制器接管。已验证身份后即使录像派发异常也不回落到普通拍照。没有修改机械同步或传感器状态。

[关机](../../analysis/firmware/standby_shutdown_109/README.md)执行准确原厂函数和新编译适配器：零计数的回调清理延后不打开保存提示，非零和清理中晚到的照片保持原厂保存等待；参数、寄存器／栈及返回路径保留。C++生命周期gate、线程、DTO、硬件I/O为明确替身，不能据此证明设备关机耗时或完整像素流水线。

未声称新的设备验收、独立克隆构建或启动失败恢复；真实RAW／Black Ref／JPEG保存、机械时序、温度与长期稳定性仍需设备结果。
