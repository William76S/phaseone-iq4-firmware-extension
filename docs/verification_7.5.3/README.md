# Host verification for IQ4 7.5.3

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## 本版结果

203对象完整开发构建和默认复建逐对象、User、FWP一致，163个hooks。68组正式主机检查通过，含新增回放取消保护与留存卡client重试；61项发布工具测试通过。`REPLAY_SAVE_CHECKS.json`另核对最终User中原厂取消函数与命令分发调用保持原字节，只改两处回放UI调用。

[原厂证据](../../analysis/firmware/jpeg_replay_save_120/README.md)区分4K共享取消链与24MP私有取消机制。主机测试不等于相机实际时序；本版拍后六宫格／100%放大、单SD保存，以及全部长期稳定性仍待设备验收。没有设备操作或GitHub发布。
