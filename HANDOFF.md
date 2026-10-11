# IQ4 项目交接

这个文件帮助新开发者或 agent 接续项目，不依赖原研究会话。

首次接手按 [AGENT_START_HERE](docs/AGENT_START_HERE.md) 开始；功能导航用 `python3 tools/repro/navigate.py --feature ID`。完整接线看 [ADDING_A_FEATURE](docs/ADDING_A_FEATURE.md)，共享资源看 [RESOURCE_LIFECYCLES](docs/RESOURCE_LIFECYCLES.md)，构建冻结与交付看 [RELEASE_WORKFLOW](docs/RELEASE_WORKFLOW.md)。当前7.0.6修正8K候选的双来源选择与缓存准入，两次完整源码构建、静态和主机回归均通过，本版设备结果仍缺。

## 当前交付

当前修复候选 **7.0.6（2026-10-11）**，机内P1Linux/IQ **7.00.6**、System **9.00.6**。只替换IQ4的Linux User应用，基线见 `BUILD.md`。FWP为14,324,404字节，SHA-256 `d20e2161a77b0a61d62ac0dbb5972db50d59d716bd6d38292552433451a6eac3`；User为14,323,336字节，SHA-256 `7b3542af8af8cbe23c420612b506775710b68f13099aab913bdc896a2388b64f`。身份入口为[SHA256SUMS](deploy/iq4_7.0.6/SHA256SUMS)。用法见 `docs/RELEASE_7.0.6.md`，限制见 `docs/KNOWN_ISSUES.md`。

7.0.5用户反馈“8K文件来源未接通”（来源阶段9、原因7）。该分支在submit的入队前拒绝，所以不是原厂实际文件读取失败。原厂请求可以同时带loader和缓存RAW，consumer优先loader；7.0.6核对并额外持有现存RAW/mono wrapper与各包、RAW blob及非零字节数，仅把私有请求的loader字段清零，选择完整缓存。原输入及producer局部loader不变，原厂正常close/unlock继续执行。纯file-only及历史文件加载仍未支持。 原厂photo ID/完整端点矩形/Request X/Y→Settings Y/X以及reader预算等此前修正继续保留；旧反馈与冻结收据不改写成成功。

本轮8K从完整RAW进行原厂四ROI渲染，全局取样拼成长边7680独立RGB，再按orientation旋转并通过100MiB有界原厂编码写卡。只准入已存在且精确匹配的RAW/mono缓存、非空包及RAW blob/字节数；8K额外保留它们直到消费者完整结束。历史fileloader不支持，Sensor+不放大。失败保留RAW，不改变原厂RAW格式。原件/线程/超时/编码清理见[8K模块](tools/firmware/jpeg_8k_80/README.md)、[调用证据](analysis/firmware/jpeg_7680_80/native_reviewer/README.md)、[资源证据](analysis/firmware/jpeg_7680_80/resource/README.md)。

旧4K、存储策略、JPEG Only退休、冷扫描、RAW模式门控、叠加、录像与中文均保留。8K尺寸独立配置，菜单实际getter勾选；收据冻结每张尺寸，失败保留RAW。DE合成仍为4K，使用独立缩小副本，一轮不要切尺寸。超时不等于原厂已停止；未出队请求可能保留有界源资源并阻止下一8K，直到实际完成或重启，不能凭时间提前释放。4K仍原路径，实际关机需验收。

开发与默认两次完整源码构建各重编译170对象、连接82 hooks，7项构建检查全部通过；逐对象、User和FWP完全一致，`exact_release_reproduced=true`。8K的12连接点、108窗口/14,320字节、29请求语义、35来源语义及114资源检查全部通过；23组正式主机回归和57项工具测试通过，记录见[verification_7.0.6](docs/verification_7.0.6/README.md)。同一新fixture旧95c877c确定性SIGABRT、新实现隔离PASS；synthetic消费异常释放只是替身，不证明原厂异常landing。开发/默认采用同一macOS arm64源码根两个全新输出目录，不是独立克隆；Linux、真实8K颜色/接缝/耗时、卡发布与关机待验收。

## 接续顺序

1. 阅读 `AGENTS.md` 和 `docs/DEVELOPMENT.md`，了解原厂/扩展的边界和当前模块。
2. 按 `BUILD.md` 准备Python 3.12+、匹配原厂包和工具链，运行 `tools/repro`；以当前清单与实际完成的7.0.6记录为准。7.0.5构建、7.0.4两输出目录以及7.0三源码目录复现是历史证据，不将旧结论当成本版成功。
3. 复用当前生产源码和最小版本证据。目录名中的数字是研究阶段标识，不等于固件版本排序；使用当前构建清单判断生效模块。
4. 对计划修改的功能补足必要主机检查，完成源码和包的身份记录。
5. 如用户提供自有 IQ4 并授权操作，先备份所改文件与配置，确认恢复边界，再由唯一设备执行者进行实际测试。

## 下一步值得验证的内容

- 首先明确完整RAW格式和新拍来源，用IIQ+JPEG验证8K是否通过请求准入并完成四块。失败记录版本、具体中英状态和源上下文，不能从7.0.4的通用请求不匹配推断输入格式。通过后检查实际长边、四块边界/颜色、横竖向、耗时、卡文件与正常关机；再覆盖JPEG Only、双卡、连续拍摄和冷启动回放。不能声称8K已在设备跑通。

- 本版中文/英文切换、三个 LV 页面标题和格式相关的剩余张数显示。
- 拍后立即进入六宫格，退出回放后检查 IIQ+JPEG/JPEG Only 的实际文件；覆盖 XQD、SD 和双卡。
- JPEG Only 下原厂帧平均/Dual EXP 的拒绝提示，以及先打开模式再改格式的门控；IIQ Only 下两张叠加与合成保存关闭。
- 普通 RAW、Black Ref Create、JPEG Only 首张及写卡失败时保留 RAW。
- XQD/SD 不同策略、满卡与移除、同名文件删除。
- JPEG Only 与叠加合成 JPEG 在冷启动、卡慢就绪、双卡、换卡、首张拍摄和存储路由切换后的列表恢复，及列表缩略图、初始回放与放大回放。
- 764p/480p 连续录像、开始停止、真实时间戳与文件关闭。
- IQ4 接 XF 时的具体 UI 和实体快门入口；现有更新包不包含 XF 机身固件，不能宣称 XF 所有控制已验证。

## 不应重新引入的内容

50%、Sensor+、24MP旧JPEG实验已撤回；本版四块ROI的8K是独立候选，不恢复旧实验；1080p 内录曾受 CPU 编码吞吐限制，当前只开放 764p/480p。旧报告和原型不代表产品能力。Capture One 同时传输 IIQ+JPEG（包括无卡 JPEG）、LUT 和硬件视频编码仍没有完成实现；存储卡 IIQ+JPEG 不能作为联机 JPEG 已接通的证据。

设备曾出现 Lock Basic 提示，之后经临时权限状态恢复，并由用户确认冷启动后保存设置成功。原因没有查实，不能归咎用户或宣称调试绝对无因果。公开文档不保留安全码、设备安全原件或私人信息；该事故不构成继续修改安全记录的授权。

仓库历史曾因隐私清理重写，保留 7.0 历史发布和验证记录，并在此基础上维护后续修订。持有清理前历史的克隆应先保存自己的改动，再重新克隆，不要合并旧历史。

研究方法与失败原因见 `docs/RESEARCH_HISTORY.md`。修改当前源码后应生成新证据，保持旧验证结果的版本含义。
