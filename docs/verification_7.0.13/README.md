# IQ4 7.0.13 验证记录

本版修复7.0.12用户报告的Manual数值页缺失和WB图标格仍为C3。原照片与设备私有信息未发布；[用户失败记录](DEVICE_UI_USER_REPORT_7.0.12.json)保留交付上下文与未独立读取版本/hash的边界。**本轮未连接相机，修复版尚未实机验收。**

- [SOURCE_BUILD](SOURCE_BUILD.json)和[REPRODUCIBILITY](REPRODUCIBILITY.json)：开发与默认两次完整重编译174对象／95hooks，各7检查通过，所有对象、User和FWP逐字节相同。来自同一macOS arm64源码根两新输出，不代表独立克隆或Linux验证。
- [ORIGINAL_PIN_CHECK](ORIGINAL_PIN_CHECK.json)：999个原厂窗口通过，仅准确登记的扩展分支允许变化。
- [MANUAL_WB_LINKED_GATES](MANUAL_WB_LINKED_GATES.json)：实际最终User的116个运行时窗口全部匹配，现有show分支准确指向登记wrapper，新grid钩子原字节和目标一致。这是文件指令检查，没有执行设备程序。
- [CURRENT_HOST_TESTS](CURRENT_HOST_TESTS.json)：29正式组通过，包括15个Manual UI进程场景、转换/异步后端/备份，以及既有JPEG、回放、遮罩、Dual EXP、Black Ref和模式联动用例。原厂图像/事件端口为明确的主机替身。
- [MANUAL_WB_UI](MANUAL_WB_UI.json)、[UI host](MANUAL_WB_UI_HOST.json)和[启动时序](MANUAL_WB_STAGE_TIMING.json)：两原WB树、完整list/DTO布局、数值页、共享草稿、当前与九格K绘制；错误分支、邻近字节、线程、未成熟manager、allocation失败拒绝。
- [MANUAL_WB_BACKEND](MANUAL_WB_BACKEND.json)和[旧后端负对照](BACKEND_NEGATIVE_REGRESSION_7.0.12.json)：正确enum ID为DTO+1c=U+24；旧源码在同一原厂布局fixture确定性失败。注册链边界/不终止链和延迟回调验证通过。
- [MANUAL_WB_CONVERSION](MANUAL_WB_CONVERSION.json)：转换源码未改，静态记录复用冻结7.0.12证据；转换主机用例已在本版29组中重新执行。[记录来源](MANUAL_WB_RECORDS.json)绑定源与hash。
- [旧运行时负对照](RUNTIME_PIN_REGRESSION_7.0.12.json)与[旧最终User审计](LEGACY_RUNTIME_AUDIT.json)：7.0.12已修改show字节被旧UI pin错误拒绝；不改写旧版验收。
- [TOOLS_TESTS](TOOLS_TESTS.json)：57个主机发布/构建工具测试通过。

[FINAL_VERIFICATION](FINAL_VERIFICATION.json)与[安装物身份](../../deploy/iq4_7.0.13/SHA256SUMS)标识本包。首次setter仍需真实UBIFS私有原件备份；Applied只表示RAM读回。真实LV、JPEG、IIQ拍摄白平衡、机内入口、重启保存与恢复等待设备结果。[本版说明](../RELEASE_7.0.13.md) · [手动WB指南](../features/manual-white-balance.md)
