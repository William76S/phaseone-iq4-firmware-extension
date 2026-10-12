# 7.0.30验证记录

182对象两次完整源码构建逐对象/User/FWP一致，119 hooks和1226原件窗口通过，43组正式主机及61项工具检查通过。未访问相机，本版实机验收待完成。

- `SOURCE_BUILD.json`、`FINAL_VERIFICATION.json`：开发与默认完整复建；182对象/User/FWP一致。
- `ORIGINAL_PIN_CHECK.json`：1226窗口，119登记hooks；没有降低原字节要求。
- `STANDBY_LINK_CHECK.json`：最终开发User的85个runtime、7个UI窗口全部匹配，新`0x8f7a2c`调用精确指向`iq4_standby_resume_lv_96`；默认User哈希与其相同。
- `CURRENT_HOST_TESTS.json`：43组正式主机回归，包括新历史LV、周期消息与并发关闭用例。
- `TOOL_TESTS.txt`：61项构建工具检查。
- `PREVIOUS_DEVICE_USER_REPORT.json`：先前固件失败反馈，具体版本未提供；不是7.0.30验收。

[原厂流程及修复依据](../../analysis/firmware/low_latency_preparation_96/IQ4_ADMISSION_FIX_7030.md)区分真实原件、主机替身、用户反馈和推断。等待测试累计15秒的原厂超时请求由主机模型返回，不是传感器在设备上待命15秒。没有测量真实同步时序、连续成功率、热量、电池或图像质量。

FWP SHA-256：`bd6a22884b67a0eba57d7d7b1b8b65b24e9b85943b70ea4a33bebbc04e696ac8`。 [设备步骤](../RELEASE_7.0.30.md)
