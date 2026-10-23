# Host verification for IQ4 7.5.11

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## 7.5.11 修复验证

- 开发构建与默认复建的203个对象、User、FWP逐字节一致；相较7.5.10仅收据对象16与图库对象29改变，其余201个对象一致。
- 69组、296次正式主机场景与61项构建工具检查通过；165处连接分支及1611个原件窗口通过。
- 收据新增真实线程锁竞争、单／双卡、写入失败、节点复用和FD退休场景。图库新增短目录内存、尾部变化、读取重试、队列竞争及实际回放入口场景。
- 收据ASan／UBSan／TSan及图库关键场景ASan／UBSan通过。同一新测试配合7.5.10旧源码，分别触发旧收据与图库断言，确认测试能发现原问题。
- 额外结果在[ADDITIONAL_HOST_CHECKS.json](ADDITIONAL_HOST_CHECKS.json)，输入和对象对照在[修复证据](../../analysis/firmware/review_fixes_130/EVIDENCE.json)。

以上为静态与主机验证；本轮没有设备连接、安装、真实图像质量或卡性能测试，硬件验收保持未完成。
