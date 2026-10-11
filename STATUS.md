# 当前状态

日期 **2026-10-11**，当前修订 **7.0.3**；P1Linux/IQ **7.00.3**、System **9.00.3**。新增长边7680的 **8K JPEG 候选**，4K继续保留。本轮未连接设备，8K成功导出和全部本版功能的实机验收均待完成。

| 层级 | 当前证据与结论 |
| --- | --- |
| 静态分析 | 原厂JPEG没有4K编码尺寸硬限制，但固定RGB区与渲染工作区不足以一次完整渲染到8K。核对12个调用点、54个ABI窗口共6408字节及86项资源指令。采用四个完整RAW ROI、全局坐标采样和独立缓冲；有界JPEG destination避免原厂增长后的指针无法返回调用方。 |
| 主机验证 | [23组正式回归](docs/verification_7.0.3/CURRENT_HOST_TESTS.json)通过，含尺寸持久化/菜单、容量、收据、RAW/Black Ref分类、卡路由、回放、叠加，以及四块/方向/超时/迟到发布/编码错误清理。实际生产解码器通过主机生成7680 JPEG的fit/crop/方向检查；这不证明设备RAW渲染成功。 |
| 源码构建 | 两个全新输出目录重编译全部170个对象，逐对象、User及FWP一致，见[SOURCE_BUILD.json](docs/verification_7.0.3/SOURCE_BUILD.json)。一个源码根，当前独立克隆和Linux未验证。 |
| 安装物 | [IQ4_7.0.3.fwp](deploy/iq4_7.0.3/IQ4_7.0.3.fwp)，14,322,892字节，SHA-256 `607f41efe760ba98a32e5f76a7016548f75652db647c1593f1b446219cb4e5b7`。源码及包的冻结记录见[FINAL_VERIFICATION.json](deploy/iq4_7.0.3/FINAL_VERIFICATION.json)。 |
| 临时/持久实机 | 本轮无设备执行。四块边界、原厂处理颜色、耗时、峰值内存、写卡、回放、连续拍摄和关机未验收；不能用主机替身或此前旧版反馈替代。 |

8K：Storage Setup → JPEG Size选择8K，质量100，保持原图比例。仅新拍仍有有效完整RAW缓存的普通照片准入；来源长边必须大于7680，Sensor+不放大，历史IIQ重新加载路径未支持。失败保留RAW，不生成小尺寸文件冒充8K。XQD/SD策略沿用，JPEG Only仍需所有必需JPEG成功关闭并发布后才清理本次RAW。Black Ref、校准和未知身份不进入该清理。

两张叠加的DE合成仍为4K，使用独立缩小副本，不改普通8K或RAW；一轮中不要切JPEG尺寸。超时会抑制晚到结果并保留源引用到实际消费者完成；永不出队的请求留下有界隔离资源，8K会保持忙直到重启，4K原路径保留。这一极端状态的实际关机仍需验证。源码入口与证据见[8K模块](tools/firmware/jpeg_8k_80/README.md)、[静态/主机记录](docs/verification_7.0.3/JPEG_8K_STATIC_HOST.json)。

沿用Ratio Mask/辅助线、Dual EXP、4K及卡路由、JPEG Only、同名删除、冷启动图库补扫、拍后回放忙重试、两张参考叠加、764p/480p H.264 MP4、容量与中文界面。RAW像素、位深、校准、黑参考、压缩和热保护继续原厂算法；本版动态范围与Black Ref实拍仍未完成。

通用全尺寸JPEG、LUT、1080p60内录、专用硬件编码、Capture One双文件/无卡JPEG传输、视频回放、XF所有实体快门适配未完成；XQD慢Ready原因未查实，应用启动失败的独立恢复未验证。

使用与验收步骤见[7.0.3说明](docs/RELEASE_7.0.3.md)，安装/禁用/恢复见[安装说明](deploy/iq4_7.0.3/README.md)。继续开发从[AGENT_START_HERE](docs/AGENT_START_HERE.md)、[功能导航](tools/repro/README.md)和[发布工作流](docs/RELEASE_WORKFLOW.md)接续；旧版本证据保持原含义。
