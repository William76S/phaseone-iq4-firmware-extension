# IQ4 7.0.28 验证

本版接入普通 JPEG 的原厂 IQP 联机传输，并为新生成的普通 JPEG 补充标准 Exif 拍摄日期。构建阶段没有连接、控制或刷写相机；随后取得下述实测传输结果，完整设备验收仍为 false。

- [41 组正式主机检查](CURRENT_HOST_TESTS.json)全部通过：原有 RAW/Black Ref 分类、卡保存、回放和扩展功能；新增 JPEG 元数据边界、4K/24MP 缓存渲染、旋转、异常/晚结果资源释放、13 种传输情形、格式快照与并发、RAW/JPEG 分阶段确认、无卡模拟、失败不退回 RAW。主机原厂对象和接口是替身，不能证明硬件执行成功。
- [61 项发布与导航工具检查](TOOLS_TESTS.json)通过。
- [源码双构建](SOURCE_BUILD.json)各 180 对象、116 hooks，逐对象、User 和 FWP 一致；[1175 个原指令窗口](ORIGINAL_PIN_CHECK.json)通过。开发和默认复建使用同一个 macOS 源码根及两个输出目录，不是独立克隆或 Linux 验收。
- [原厂 IQP 研究](../../analysis/firmware/jpeg_host_transfer/IQ4_FRESH_TRANSFER.md)确认原先固定 IIQ 的保存入口、Write/Close、传输确认和生命周期；[RAW 缓存渲染契约](../../analysis/firmware/tether_jpeg_97/CACHED_RAW_RENDER.md)记录原厂渲染与所有权证据。
- [初次Capture One本机静态检查](../../analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_HOST_COMPATIBILITY.md)当时仅支持测试接收通道，未验证上层命名。后续实测确认ACK与有效字节传输不能证明自动入库；新增[后缀覆盖分析](../../analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md)和[IQP格式信号边界](../../analysis/firmware/jpeg_host_transfer/IQP_FORMAT_SIGNAL_7_0_28.md)定位当前失败。
- 实际桌面 UI 观察：Capture One 16.7.7.19 的读卡器导入窗口识别 19 张真实 JPG；选择 JPEG 文件类型筛选后可见。未导入、改写或删除照片。该观察不属于新固件设备验收。

## 2026-10-13实测补充（不改冻结构建记录）

[匿名设备观测记录](TETHER_DEVICE_OBSERVATION.json)。

7.0.28 在 Capture One 16.7.7.19 的一次 **4K、IIQ+JPEG、空命名模板**实测已自动保存、入库并显示 IIQ 和 JPG，JPEG为3840×2880。此前使用 `Name and Camera Counter` 时，主机将有效JPEG强制命名为`.iiq`导致入库失败；这个非空模板问题仍存在。 第一次失败样本与另存副本保留。空模板后新拍RAW为119,652,878字节，JPG为1,736,923字节、3840×2880；文件头尾、实际扩展名、两张新缩略图及选中JPG显示均已确认。这个结果只验收一次指定配置，不能将本版标为完整联机验收成功。

已通过一次实拍的临时主机兼容设置：在 Capture One 当前会话的 Next Capture Naming 中清空 Format，Sample 显示 `EmptyName`。新照片实际生成 `EmptyName.IIQ` 和 `EmptyName.JPG`，两张缩略图自动入库，JPG可显示；用户反馈未报错。代价是基础命名变为 `EmptyName`。恢复原命名可选 `Name and Camera Counter`，但该设置下JPEG后缀覆盖问题仍未修复。未更换或重建固件；连续拍摄、JPEG Only、24MP、无卡及断线恢复尚未验收。

待验收：空模板下连续自动收片、24MP联机、JPEG Only不接收IIQ、无卡输出、断连/重连、拒收、重试和有未保存照片时关机。独立 DE 合成文件不进入自动联机推送；通过相机 USB 导入历史单独 JPG 尚未接通。

[安装与恢复](../../deploy/iq4_7.0.28/README.md) · [版本说明](../RELEASE_7.0.28.md)
