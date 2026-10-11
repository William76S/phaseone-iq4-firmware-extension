# 当前状态

日期 **2026-10-11**，当前修订 **7.0.4**；P1Linux/IQ **7.00.4**、System **9.00.4**。本版修正长边7680的 **8K JPEG 候选**的源对象校验与解码预算，4K继续保留。7.0.3交付后的用户实机反馈为“8K原始图像不支持（9）”，具体拒绝子条件未知；这是有效失败反馈。本轮未连接设备，不能据静态修复宣称8K已成功导出，全部本版功能的实机验收仍待完成。

| 层级 | 当前证据与结论 |
| --- | --- |
| 静态分析 | 原厂JPEG没有4K编码尺寸硬限制；当前固定RGB区与渲染工作区不能仅改倍率就完成一次全幅8K渲染，这不等于硬件极限。核对12个调用点、71个ABI窗口共9944字节及114项资源指令。修正把完整RAW数据包误当解码视图的ABI校验，改从本次原厂reader取得尺寸、裁切与16-bit解码预算，并为8种源拒绝条件提供可读详情。四个完整RAW ROI、全局坐标采样、独立缓冲和有界JPEG destination继续保留。 |
| 主机验证 | [23组正式回归](docs/verification_7.0.4/CURRENT_HOST_TESTS.json)及57项工具测试通过，含尺寸持久化/菜单、容量、收据、RAW/Black Ref分类、卡路由、回放、叠加，以及四块/方向/超时/迟到发布/编码错误清理。新增RAW数据包与解码视图分离、原厂reader预算校验；主机通过不证明设备RAW渲染成功。 |
| 源码构建 | 开发与默认构建在两个全新输出目录重编译全部170个对象、检查82个hook，所有检查通过。逐对象、User及FWP一致，默认复建记录 `exact_release_reproduced=true`，见[SOURCE_BUILD.json](docs/verification_7.0.4/SOURCE_BUILD.json)。一个源码根，当前独立克隆和Linux未验证。 |
| 安装物 | [IQ4_7.0.4.fwp](deploy/iq4_7.0.4/IQ4_7.0.4.fwp)，14,323,476字节，SHA-256 `1a27337349289f1c4b49cb2d476f52706bdf41eb6ac6e4cb5067237a01b5eb72`。User为14,322,408字节，SHA-256 `76f7b960feb335cbed365a9cd1aac292427cdae412efc5da254583bdbadee7ad`。冻结记录见[FINAL_VERIFICATION.json](deploy/iq4_7.0.4/FINAL_VERIFICATION.json)。 |
| 临时/持久实机 | 本轮无设备执行。四块边界、原厂处理颜色、耗时、峰值内存、写卡、回放、连续拍摄和关机未验收；不能用主机替身或此前旧版反馈替代。 |

8K：Storage Setup → JPEG Size选择8K，质量100，保持原图比例。仅新拍仍有有效完整RAW缓存的普通照片准入；来源长边必须大于7680，Sensor+不放大，历史IIQ重新加载路径未支持。失败保留RAW，不生成小尺寸文件冒充8K。XQD/SD策略沿用，JPEG Only仍需所有必需JPEG成功关闭并发布后才清理本次RAW。Black Ref、校准和未知身份不进入该清理。

两张叠加的DE合成仍为4K，使用独立缩小副本，不改普通8K或RAW；一轮中不要切JPEG尺寸。超时会抑制晚到结果并保留源引用到实际消费者完成；永不出队的请求留下有界隔离资源，8K会保持忙直到重启，4K原路径保留。这一极端状态的实际关机仍需验证。源码入口与证据见[8K模块](tools/firmware/jpeg_8k_80/README.md)、[静态/主机记录](docs/verification_7.0.4/JPEG_8K_STATIC_HOST.json)。

沿用Ratio Mask/辅助线、Dual EXP、4K及卡路由、JPEG Only、同名删除、冷启动图库补扫、拍后回放忙重试、两张参考叠加、764p/480p H.264 MP4、容量与中文界面。RAW像素、位深、校准、黑参考、压缩和热保护继续原厂算法；本版动态范围与Black Ref实拍仍未完成。

通用全尺寸JPEG、LUT、1080p60内录、专用硬件编码、Capture One双文件/无卡JPEG传输、视频回放、XF所有实体快门适配未完成；XQD慢Ready原因未查实，应用启动失败的独立恢复未验证。

使用与验收步骤见[7.0.4说明](docs/RELEASE_7.0.4.md)，安装/禁用/恢复见[安装说明](deploy/iq4_7.0.4/README.md)。继续开发从[AGENT_START_HERE](docs/AGENT_START_HERE.md)、[功能导航](tools/repro/README.md)和[发布工作流](docs/RELEASE_WORKFLOW.md)接续；旧版本证据保持原含义。
