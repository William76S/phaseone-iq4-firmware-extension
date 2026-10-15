# 7.1.17验证范围

用户确认无卡联机拍完第一张后无法切换输出格式，反馈记录见[旧版症状](../../analysis/firmware/cardless_output_110/DEVICE_REPORT_PRIOR.json)。本版未连接或刷写相机。

- [源码构建](SOURCE_BUILD.json)：195对象开发／默认两次完整源码构建逐对象、User、FWP一致；同一macOS源码根的两个新输出目录。
- [原件检查](ORIGINAL_PIN_CHECK.json)：159 hooks、1572原件窗口通过。收据新增的运行期原字节和精确调用约束另由[独立链接检查](../../analysis/firmware/cardless_output_110/LINKED_RECEIPT_CHECKS.json)验证。
- [正式主机用例](CURRENT_HOST_TESTS.json)：56组全部通过。收据包含182组文件／生命周期场景，新增无卡完成释放、真实与迟到卡保护、独立IQP快照、锁争用、重复通知、槽复用、原返回／异常及保留RAW文件等分支。
- [附加检查](ADDITIONAL_HOST_CHECKS.json)：61项构建工具测试、精确原厂路由模拟、菜单和翻译检查。既有延迟／待命等10组182个运行期窗口接受最终User。

## 修复与边界

[完成边界](../../analysis/firmware/cardless_output_110/README.md)发生于原厂全部目标完成后，另核最终SD／XQD位。不会用第一次路由卡位为零来猜无卡，因为卡可能延后就绪。每条收据的唯一串号完成标记保证锁争用时不丢通知，复用槽位不接受旧通知；任何真实卡、文件、worker或作用域占用仍由其原有所有者处理。

独立IQP任务及拍摄时冻结的格式／尺寸不变；未清空JPEG pending或取消传输。原厂RAW／Black Ref／压缩和像素处理未修改。无卡JPEG Only模式限制读取稳定的当前输出选择，不再要求物理卡存在；无效或未初始化配置仍为未知。

[待命菜单](../../analysis/firmware/standby_menu_cleanup_110/README.md)删除同步诊断、14项读数及56条诊断专用翻译；原版、总是待命和LV暂停保留，内部生命周期观察仍存在。

原厂指令模拟的锁、队列和OS服务使用替身；主机测试不证明Capture One正确保存、相机开机或真实拍摄。当前固件无卡连续拍摄／格式切换及慢卡组合仍待设备验收，未声称独立克隆复现或启动失败恢复。
