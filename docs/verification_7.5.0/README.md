# IQ4 7.5 构建与验证

本目录记录2026-10-17的静态／主机验证。本轮没有访问或刷写相机，不代表功耗、温度、低档长期驻留、启动失败恢复或全部拍摄组合的设备验收。

- [SOURCE_BUILD.json](SOURCE_BUILD.json)：同一源码根生成两个独立输出目录；203对象、User和FWP全部逐字节一致，不等于独立clone验证。
- [FINAL_VERIFICATION.json](FINAL_VERIFICATION.json)：版本、产物哈希、源码身份及68组正式主机用例；[原件检查](ORIGINAL_PIN_CHECK.json)保留1591窗口，链接保留161 hooks。
- [ADDITIONAL_HOST_CHECKS.json](ADDITIONAL_HOST_CHECKS.json)：附加证据身份清单。[运行时／配置消毒器](SANITIZER_TESTS.json)、[61项工具测试](TOOL_TESTS.json)、[JPEG worker启动顺序](STARTUP_CONSTRUCTOR.json)、[无卡准入审查](CARDLESS_IDLE_REVIEW.json)。
- [PASSIVE_TETHER.json](PASSIVE_TETHER.json)：精确原厂USB连接和Ping路径、50处资源注册调用的离线核查。单纯联机不直接持有Working；当前Capture One轮询和硬件低档驻留未测。
- [PERSPECTIVE_CAPTURE.json](PERSPECTIVE_CAPTURE.json)：对应照片的拍摄准备角度、冻结身份和晚结果测试，以及原厂指令模拟。没有证明曝光瞬间采样。

长曝光／帧平均／Black Ref的零CPU等待测试覆盖所有允许低档入口、嵌套任务、异常与恢复失败。原厂资源未释放时不准降档；恢复失败不能宣称已经恢复性能。RAW、黑参考、校准及原厂热保护逻辑未改。

[本版说明](../RELEASE7.5.0.md) · [固件](../../deploy/iq4_7.5.0/README.md)
