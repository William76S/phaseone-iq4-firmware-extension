# 当前状态

日期 **2026-10-11**，当前修复候选 **7.0.6**；目标P1Linux/IQ **7.00.6**、System **9.00.6**。7.0.5用户反馈“8K文件来源未接通”（来源阶段9、原因7）。该分支在submit的入队前拒绝，所以不是原厂实际文件读取失败。原厂请求可以同时带loader和缓存RAW，consumer优先loader；7.0.6核对并额外持有现存RAW/mono wrapper与各包、RAW blob及非零字节数，仅把私有请求的loader字段清零，选择完整缓存。原输入及producer局部loader不变，原厂正常close/unlock继续执行。纯file-only及历史文件加载仍未支持。 用户已在相机上测试本版：选择8K、RAW格式IIQ16EX，可以拍摄并生成保存JPEG，但画面出现重复彩条和大片黑区，8K图像正确性验收失败。本执行者没有联机操作设备。

| 层级 | 当前证据与结论 |
| --- | --- |
| 静态分析 | 原厂loader与缓存可同时存在，consumer优先loader。本版先验证现存RAW/mono slots及实际包/blob/非零字节数，保留缓存租约，只对精确私有请求清空r38。12连接点、108窗口/14,320字节、29请求语义、35来源语义与114资源检查全部通过，并绑定本版User。 |
| 主机验证 | 新fixture覆盖BOTH/cache-only成功、file-only/缺mono/包/blob/空长度拒绝、原Request不变、producer loader正常清理、独立缓存租约、迟到消费者与foreign4K不改来源。旧95c877c在相同BOTH成功断言确定性SIGABRT，新实现通过。23正式组与57工具测试全部通过，见[主机回归](docs/verification_7.0.6/CURRENT_HOST_TESTS.json)。不运行真实RAW renderer，synthetic异常租约不证明native异常landing。 |
| 源码构建 | 开发和默认完整构建各重编译170对象、连接82 hooks，7项构建检查全部通过；逐对象、User及FWP完全一致，`exact_release_reproduced=true`，见[SOURCE_BUILD.json](docs/verification_7.0.6/SOURCE_BUILD.json)。同一macOS arm64源码根两个全新输出目录，不是独立克隆；Linux与设备另验。 |
| 安装物 | [IQ4_7.0.6.fwp](deploy/iq4_7.0.6/IQ4_7.0.6.fwp)：14,324,404字节，SHA-256 `d20e2161a77b0a61d62ac0dbb5972db50d59d716bd6d38292552433451a6eac3`。User：14,323,336字节，SHA-256 `7b3542af8af8cbe23c420612b506775710b68f13099aab913bdc896a2388b64f`；见[FINAL_VERIFICATION.json](deploy/iq4_7.0.6/FINAL_VERIFICATION.json)。 |
| 临时/持久实机 | 用户报告7.0.6在8K模式、IIQ16EX下可拍摄并生成保存JPEG，但存在每半幅顶部彩色拉伸条带、重复内容和大片黑区，不能算8K成功。当前4K未测试；包哈希未从设备独立读回，原始JPEG尚未取得，用户报告文件尺寸为5760×7680；现有截图为1280×960，尚未独立验证原文件尺寸或像素布局。其余性能、连续拍摄、关机及持久回归未验收。 |

当前继续排查的是**错图**，而不是把“生成了文件”记成验收成功。已确认的`view_bounds`校验X/Y对应关系修正，以及更贴近原厂RGBA转packed RGB的测试已完成未发布源码修改；23组正式主机回归通过，新增非对称起点/行填充/独立平面与3项变异检查通过，见[排查记录](analysis/firmware/jpeg_7680_80/PIXEL_HOST_CHECKS.json)；这不是已证实的错图根因或修复结果。**尚无新的FWP**，安装物仍为上述冻结7.0.6，原23组/57项等主机证据只覆盖其原有范围，不证明像素正确。

8K：Storage Setup → JPEG Size选择8K，质量100、长边7680、保持比例。普通新拍的完整RAW与mono缓存均须精确可保留，各包、RAW blob及字节数有效；纯文件来源、历史IIQ加载不支持。Sensor+不放大；失败保留RAW，不生成小尺寸文件冒充8K。XQD/SD策略沿用，JPEG Only仍需所有必需JPEG成功关闭并发布后才清理本次RAW；Black Ref、校准与未知身份除外。

两张叠加的DE合成仍为4K，使用独立缩小副本，不改普通8K或RAW；一轮中不要切JPEG尺寸。超时会抑制晚到结果并保留源引用到实际消费者完成；永不出队的请求留下有界隔离资源，8K会保持忙直到实际完成或重启，4K原路径保留。这一极端状态的实际关机仍需验证。源码入口与最终证据入口见[8K模块](tools/firmware/jpeg_8k_80/README.md)、[静态/主机记录](docs/verification_7.0.6/JPEG_8K_STATIC_HOST.json)。

沿用Ratio Mask/辅助线、Dual EXP、4K及卡路由、JPEG Only、同名删除、冷启动图库补扫、拍后回放忙重试、两张参考叠加、764p/480p H.264 MP4、容量与中文界面。RAW像素、位深、校准、黑参考、压缩和热保护继续原厂算法；本版动态范围与Black Ref实拍仍未完成。

通用全尺寸JPEG、LUT、1080p60内录、专用硬件编码、Capture One双文件/无卡JPEG传输、视频回放、XF所有实体快门适配未完成；XQD慢Ready原因未查实，应用启动失败的独立恢复未验证。

使用与验收步骤见[7.0.6说明](docs/RELEASE_7.0.6.md)，安装/禁用/恢复见[安装说明](deploy/iq4_7.0.6/README.md)。继续开发从[AGENT_START_HERE](docs/AGENT_START_HERE.md)、[功能导航](tools/repro/README.md)和[发布工作流](docs/RELEASE_WORKFLOW.md)接续；旧版本证据保持原含义。
