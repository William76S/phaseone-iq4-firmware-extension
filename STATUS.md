# 当前状态

日期 **2026-10-11**，当前修复候选 **7.0.5**；目标 P1Linux/IQ **7.00.5**、System **9.00.5**。本版修正长边7680的 **8K JPEG 候选**的照片编号、完整矩形及 ROI 坐标传递，4K继续保留。7.0.4 用户实机反馈为“8K渲染请求不匹配”（来源阶段9、原因6）；未提供 RAW 格式或新拍/历史来源，不能推断其输入。此前7.0.3“8K原始图像不支持”仍是该版失败反馈。本轮未连接设备，不能据代码修正宣称8K已成功导出，本版设备验收未完成。

| 层级 | 当前证据与结论 |
| --- | --- |
| 静态分析 | 照片编号 `node+0xdc` 不同于图库索引；原厂完整矩形通过 `457cf0/487e98` 构造/变换后比较24字节对象，0角端点范围为W−1/H−1。Request为X/Y，consumer转换为Settings的Y/X。12个8K连接点、96个原件窗口共13,324字节、29项请求语义和114项资源检查通过；绑定本版User，不等于设备渲染成功。 |
| 主机验证 | 新替身区分图库索引42与照片编号4242，也接受有效编号0；按原厂W−1/H−1端点、半像素+6取整和边界夹取模拟转换，并检查Request的X/Y转为Settings的Y/X。相同新用例使旧7.0.4提交aa21e18确定性SIGABRT，新实现通过。23组正式主机回归、57项工具测试通过，见[主机回归](docs/verification_7.0.5/CURRENT_HOST_TESTS.json)；不执行原厂RAW renderer。 |
| 源码构建 | 170对象/82 hooks。macOS arm64同一源码根两个全新输出目录的开发/默认完整构建通过，逐对象及User/FWP完全一致，`exact_release_reproduced=true`，见[SOURCE_BUILD.json](docs/verification_7.0.5/SOURCE_BUILD.json)。两输出目录不是独立克隆，Linux与设备需单独验证。 |
| 安装物 | [IQ4_7.0.5.fwp](deploy/iq4_7.0.5/IQ4_7.0.5.fwp)：14,324,100字节，SHA-256 `7220a72aea10cbeb73694d3cf6c0f77fffdd7bc15b93cc0248891170434ba72e`；User：14,323,032字节，SHA-256 `f06e8ede0b93b3ea620ce358c66063a78d92b10437dcbf3b3a591594c1d2a86e`。对应[FINAL_VERIFICATION.json](deploy/iq4_7.0.5/FINAL_VERIFICATION.json)。 |
| 临时/持久实机 | 本轮无设备执行。四块边界、原厂处理颜色、耗时、峰值内存、写卡、回放、连续拍摄和关机未验收；不能用主机替身或此前旧版反馈替代。 |

8K：Storage Setup → JPEG Size选择8K，质量100，保持原图比例。仅新拍仍有有效完整RAW缓存的普通照片准入；来源长边必须大于7680，Sensor+不放大，历史IIQ重新加载路径未支持。失败保留RAW，不生成小尺寸文件冒充8K。XQD/SD策略沿用，JPEG Only仍需所有必需JPEG成功关闭并发布后才清理本次RAW。Black Ref、校准和未知身份不进入该清理。

两张叠加的DE合成仍为4K，使用独立缩小副本，不改普通8K或RAW；一轮中不要切JPEG尺寸。超时会抑制晚到结果并保留源引用到实际消费者完成；永不出队的请求留下有界隔离资源，8K会保持忙直到实际完成或重启，4K原路径保留。这一极端状态的实际关机仍需验证。源码入口与最终证据入口见[8K模块](tools/firmware/jpeg_8k_80/README.md)、[静态/主机记录](docs/verification_7.0.5/JPEG_8K_STATIC_HOST.json)。

沿用Ratio Mask/辅助线、Dual EXP、4K及卡路由、JPEG Only、同名删除、冷启动图库补扫、拍后回放忙重试、两张参考叠加、764p/480p H.264 MP4、容量与中文界面。RAW像素、位深、校准、黑参考、压缩和热保护继续原厂算法；本版动态范围与Black Ref实拍仍未完成。

通用全尺寸JPEG、LUT、1080p60内录、专用硬件编码、Capture One双文件/无卡JPEG传输、视频回放、XF所有实体快门适配未完成；XQD慢Ready原因未查实，应用启动失败的独立恢复未验证。

使用与验收步骤见[7.0.5说明](docs/RELEASE_7.0.5.md)，安装/禁用/恢复见[安装说明](deploy/iq4_7.0.5/README.md)。继续开发从[AGENT_START_HERE](docs/AGENT_START_HERE.md)、[功能导航](tools/repro/README.md)和[发布工作流](docs/RELEASE_WORKFLOW.md)接续；旧版本证据保持原含义。
