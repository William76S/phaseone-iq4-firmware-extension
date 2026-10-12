# IQ4 7.0.28 验证

本版接入普通 JPEG 的原厂 IQP 联机传输，并为新生成的普通 JPEG 补充标准 Exif 拍摄日期。没有连接、控制或刷写相机，设备验收为 false。

- [41 组正式主机检查](CURRENT_HOST_TESTS.json)全部通过：原有 RAW/Black Ref 分类、卡保存、回放和扩展功能；新增 JPEG 元数据边界、4K/24MP 缓存渲染、旋转、异常/晚结果资源释放、13 种传输情形、格式快照与并发、RAW/JPEG 分阶段确认、无卡模拟、失败不退回 RAW。主机原厂对象和接口是替身，不能证明硬件执行成功。
- [61 项发布与导航工具检查](TOOLS_TESTS.json)通过。
- [源码双构建](SOURCE_BUILD.json)各 180 对象、116 hooks，逐对象、User 和 FWP 一致；[1175 个原指令窗口](ORIGINAL_PIN_CHECK.json)通过。开发和默认复建使用同一个 macOS 源码根及两个输出目录，不是独立克隆或 Linux 验收。
- [原厂 IQP 研究](../../analysis/firmware/jpeg_host_transfer/IQ4_FRESH_TRANSFER.md)确认原先固定 IIQ 的保存入口、Write/Close、传输确认和生命周期；[RAW 缓存渲染契约](../../analysis/firmware/tether_jpeg_97/CACHED_RAW_RENDER.md)记录原厂渲染与所有权证据。
- [Capture One 本机静态检查](../../analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_HOST_COMPATIBILITY.md)支持对 JPEG 新文件通道进行实机测试。协议确认发生在接收队列之后，不等待最终保存/解码，不能把 ACK 写成 Capture One 实际收图成功。
- 实际桌面 UI 观察：Capture One 16.7.7.19 的读卡器导入窗口识别 19 张真实 JPG；选择 JPEG 文件类型筛选后可见。未导入、改写或删除照片。该观察不属于新固件设备验收。

待验收：Capture One 接收并打开 4K/24MP JPG、JPEG Only 不接收 IIQ、IIQ+JPEG 两文件保存、无卡输出、断连/重连、拒收、重试和有未保存照片时关机。独立 DE 合成文件不进入自动联机推送；通过相机 USB 导入历史单独 JPG 尚未接通。

[安装与恢复](../../deploy/iq4_7.0.28/README.md) · [版本说明](../RELEASE_7.0.28.md)
