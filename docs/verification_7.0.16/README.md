# IQ4 7.0.16 验证

- [用户症状](DEVICE_REPORT.json)：开机后需先拍一次才看见旧JPG及IIQ+JPG标记。用户实际安装包hash未核对。
- [根因、原厂证据和旧源负对照](../../analysis/firmware/jpeg_cold_wakeup_87/README.md)：旧代码在相同新用例下失败；当前代码通过。涵盖等待后才到的请求、原调用200ms短超时、真实临时目录、有效JPG配对标记且不产生重复记录。
- [29组正式主机回归](CURRENT_HOST_TESTS.json)及[57工具测试](TOOLS_TESTS.json)通过；包括原RAW/Black Ref分类、JPEG发布/清理、目录与卡忙、录像延后、WB和遮罩回归。
- [完整开发构建](SOURCE_BUILD.json)与[默认复建](REPRODUCIBILITY.json)各174对象、98 hooks、1017个原厂指令窗口，所有对象及User/FWP一致。
- [最终身份](FINAL_VERIFICATION.json)。同一macOS源码根两次构建不是独立克隆、Linux或相机验证。

本轮没有访问相机；需安装后不拍摄直接进入回放，确认普通JPEG Only、同名IIQ+JPEG标记、DE合成图均可出现。当前目录最多1024候选，每批四个；卡忙或录像时延后，未声明全卡所有历史目录或即时完成。
