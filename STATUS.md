# 当前状态

日期 **2026-10-11**，当前修订 **7.0.2**；P1Linux/IQ **7.00.2**、System **9.00.2**。

仓库开发入口已更新：新增 [agent 接入指南](docs/AGENT_START_HERE.md)、[真实接入范例](docs/ADDING_A_FEATURE.md)、[资源生命周期](docs/RESOURCE_LIFECYCLES.md)和[发布工作流](docs/RELEASE_WORKFLOW.md)。功能导航动态解析当前生产清单；冻结与归集工具默认只预览。57 项工具测试通过，真实开发构建的冻结 dry-run 通过；完整 apply/归集流程使用临时文件 fixtures 验证。完整默认复建的167对象、User和FWP继续匹配已发布7.0.2，18组主机回归通过；未修改设备或旧发布证据。详见 [工具维护验证](docs/verification_tooling_2026-10-11/README.md)。

| 项目 | 当前结果 |
| --- | --- |
| 安装物 | 精确大小、哈希和日期见 [SHA256SUMS](deploy/iq4_7.0.2/SHA256SUMS) 与 [FINAL_VERIFICATION.json](deploy/iq4_7.0.2/FINAL_VERIFICATION.json)。本轮未连接设备，实机验收待完成。 |
| 拍后立即回放的JPEG保存 | 静态确认原厂4K渲染忙返回7被旧封装当成永久失败。只在编码前、未发布、JPEG任务租用释放、同一拍摄/目录身份仍成立时保留原任务，由原厂工作线程重试。主机连续忙20次后第21次保存成功；失败保留RAW。 |
| 格式联动 | 当前有效JPEG Only拒绝原厂帧平均和Dual EXP，已打开RAW模式时先退出再改JPEG Only；使用原厂中英提示。Black Ref保持原厂路径。 |
| 两张叠加 | 三种格式均可参考预览；IIQ Only强制关闭合成JPEG。已复制首张参考跨原厂缓冲回收保留，第二张结束；借用缓冲与合成身份的线程交错检查通过。 |
| 主机检查 | [18组正式回归](docs/verification_7.0.2/CURRENT_HOST_TESTS.json)通过，包括32个JPEG worker场景、51组RAW收据、叠加与54种卡/格式组合；Black Ref分类768例。原厂传感器/卡/UI端口为测试替身。 |
| 静态检查 | [JPEG重试27条指令](docs/verification_7.0.2/NATIVE_JPEG_RETRY.json)、[模式派发ABI](docs/verification_7.0.2/NATIVE_MODE_COUPLING.json)、冷扫描16条指令与[全部原指令窗口](docs/verification_7.0.2/ORIGINAL_PIN_CHECK.json)核对。 |
| 源码构建 | 两个全新输出目录重编译全部167个对象，逐对象、User与FWP一致，见 [SOURCE_BUILD.json](docs/verification_7.0.2/SOURCE_BUILD.json)。只有一个源码根；当前独立源码克隆/Linux未验证。 |
| RAW与Black Ref | 原厂像素、校准、位深、压缩和热保护保持原流程；主机分类与清理检查通过。本版动态范围及Black Ref实拍未完成。 |
| 历史与未完成项 | 7.0.1冷启动JPEG登记修复、7.0三目录构建证据保留原版本含义。先前用户成功反馈不代表当前全部格式/卡/机身组合已通过。 |

当前只提供原厂4K JPEG及764p/480p H.264 MP4。更大JPEG、LUT、1080p60内录、专用硬件编码、Capture One同时传输IIQ+JPEG（包括无卡JPEG）、机内视频回放和XF全部实体快门未完成；XQD慢Ready原因未查实。独立应用启动失败恢复未验证。

本版设备待验收：拍后立即六宫格补写JPEG；两类RAW模式与JPEGOnly限制；IIQOnly的两张参考叠加、合成保存关闭；重启回放、首张、双卡、卡慢就绪/移除、BlackRef和普通RAW。用法见 [RELEASE_7.0.2.md](docs/RELEASE_7.0.2.md)，限制见 [KNOWN_ISSUES.md](docs/KNOWN_ISSUES.md)。
