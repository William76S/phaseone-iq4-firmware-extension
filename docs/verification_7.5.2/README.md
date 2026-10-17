# 7.5.2 构建和验证

203对象两次完整源码构建，逐对象、User与FWP一致。68组正式主机回归与61项构建工具测试通过。原厂唤醒链静态检查通过；新增五段运行时原件窗口与最终User逐字节相同。

新增SD回归区分pending标记与唤醒事件、验证通知顺序、重复轮询、锁外重入、通知异常重试及保存后收据释放。主机使用替身文件／原厂端口，不是完整设备线程执行。

7.5.1用户实机复测失败，本次明确记录为未解决。7.5.2补发原厂照片通知，但没有连接或刷写相机，设备结果待确认。

- [源码复建](SOURCE_BUILD.json)
- [正式主机检查](CURRENT_HOST_TESTS.json)
- [额外检查](ADDITIONAL_HOST_CHECKS.json)
- [原厂唤醒指令](../../analysis/firmware/sd_jpeg_wakeup_119/NATIVE_RESULT.json)
