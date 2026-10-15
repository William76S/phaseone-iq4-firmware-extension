# 7.1.15验证范围

本版针对7.1.14三处实机界面失败；[用户报告](../../analysis/firmware/delay_ui_108/DEVICE_REPORT_7.1.14.json)明确区别于此前离线通过。

## 构建与主机

- [完整源码构建](SOURCE_BUILD.json)：195对象开发构建与默认复建逐对象、User、FWP相同；同一macOS源码根的两个新输出目录。
- [原字节检查](ORIGINAL_PIN_CHECK.json)：157 hooks和1572原件窗口。
- [正式主机回归](CURRENT_HOST_TESTS.json)：56组通过。
- [附加检查](ADDITIONAL_HOST_CHECKS.json)：61项构建工具检查及本轮原厂指令链，边界和结论分别记录。

## 本轮定位

1. [待命绘制](../../analysis/firmware/standby_draw_108/)：普通控件实际绑定SequenceStartDelayMs，旧检查错认字段；机械快门页使用另一类控件和三层布局，旧身份检查必拒；真实Bool构造的+8副表地址也与旧人工测试不符。独立小快门图标另有draw路径，现同时覆盖。
2. [延迟图标](../../analysis/firmware/delay_shortcut_icon_108/)：原枚举只支持六个值，自定义秒数落到没有图标的备用label。保留全部原有映射，仅补上开启图标；运行期精确兼容已有Manual WB构造补丁。
3. [DE／FA计时链](../../analysis/firmware/delay_tools_108/PRODUCTION_CHAIN_EVIDENCE.json)：实际编译cancel／toolUI与原厂Remote路由、计时票据、按钮绘制串联，不stub倒计时查询。执行原厂Bool／UInt构造，不沿用错误手填副表；FA首帧等待确认Start可见、进度隐藏。取消、迟到事件不误拍、再次开始到期提交均执行。
4. [最终运行期窗口](../../analysis/firmware/delay_ui_108/LINKED_RUNTIME_PINS.json)：最终User按各模块实际允许的精确分支核对，10组182窗口均接受最终User，并覆盖手动白平衡的共享绘制。防止仅构建接受而运行期自拒。

无相机访问、无自动刷写、无GitHub发布。OS服务、计时队列投递、TLS以及最终绘图像素仍有明确测试替身；不是相机显示、快门时序、RAW画质或完整稳定性验收。

本轮检查曾拒绝两个未交付包，原因和身份见[首次拒绝](../../analysis/firmware/delay_ui_108/REJECTED_BUILD.json)及[共享图标窗口拒绝](../../analysis/firmware/delay_ui_108/REJECTED_BUILD_IMAGE_PIN.json)。它们不是本版最终包。
