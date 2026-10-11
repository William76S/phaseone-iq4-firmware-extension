# IQ4 项目交接

这个文件帮助新开发者或 agent 接续项目，不依赖原研究会话。

首次接手按 [AGENT_START_HERE](docs/AGENT_START_HERE.md) 开始；功能导航用 `python3 tools/repro/navigate.py --feature ID`。完整接线看 [ADDING_A_FEATURE](docs/ADDING_A_FEATURE.md)，共享资源看 [RESOURCE_LIFECYCLES](docs/RESOURCE_LIFECYCLES.md)，构建冻结与交付看 [RELEASE_WORKFLOW](docs/RELEASE_WORKFLOW.md)。当前7.0.3新增8K JPEG候选，尚待实机验收。

## 当前交付

当前修订 **7.0.3（2026-10-11）**，P1Linux/IQ **7.00.3**，System **9.00.3**。只替换 IQ4 的 Linux User 应用；基线、原件输入和构建命令见 `BUILD.md`，身份见 [SHA256SUMS](deploy/iq4_7.0.3/SHA256SUMS)。用法见 `docs/RELEASE_7.0.3.md`，限制见 `docs/KNOWN_ISSUES.md`。

本轮8K使用完整RAW的原厂四块ROI渲染，以全局坐标拼成长边7680的独立RGB，按原厂orientation旋转，再通过容量100MiB的有界原厂JPEG输出接到现有卡发布。仅新拍仍有精确RAW缓存的普通照片准入；源长边必须大于7680，Sensor+及历史IIQ文件loader不支持。不放大4K/thumbnail，不自动修改RAW格式，不发布失败/不完整结果。原件证据、线程所有权、超时/晚到consumer与原厂setjmp编码清理见[8K模块](tools/firmware/jpeg_8k_80/README.md)、[调用证据](analysis/firmware/jpeg_7680_80/native_reviewer/README.md)、[资源证据](analysis/firmware/jpeg_7680_80/resource/README.md)。

旧4K、存储策略、JPEG Only退休、冷扫描、RAW模式门控、叠加、录像与中文均保留。8K尺寸独立配置，菜单实际getter勾选；收据冻结每张尺寸，失败保留RAW。DE合成仍为4K，使用独立缩小副本，一轮不要切尺寸。超时不等于原厂已停止；未出队请求可能保留有界源资源并阻止下一8K，直到实际完成或重启，不能凭时间提前释放。4K仍原路径，实际关机需验收。

本版同一源码根两个全新输出目录重编译170对象，逐对象、User/FWP一致；23组主机回归通过。没有当前独立克隆/Linux/设备执行。记录见[verification_7.0.3](docs/verification_7.0.3/README.md)；当前8K设备画质、接缝、连续拍摄、卡发布、回放和关机待验收。旧版本验证保持原含义。

## 接续顺序

1. 阅读 `AGENTS.md` 和 `docs/DEVELOPMENT.md`，了解原厂/扩展的边界和当前模块。
2. 按 `BUILD.md` 准备 Python 3.12+、匹配原厂包和工具链，运行 `tools/repro`。7.0.3 已有同一源码根、两个全新输出目录的构建结果；7.0 的三源码目录复现是历史证据。不引用旧对象或将旧结论当成本版克隆复现。
3. 复用当前生产源码和最小版本证据。目录名中的数字是研究阶段标识，不等于固件版本排序；使用当前构建清单判断生效模块。
4. 对计划修改的功能补足必要主机检查，完成源码和包的身份记录。
5. 如用户提供自有 IQ4 并授权操作，先备份所改文件与配置，确认恢复边界，再由唯一设备执行者进行实际测试。

## 下一步值得验证的内容

- 首先用完整RAW普通拍摄+IIQ+JPEG验证8K真实长边、四块边界/颜色、横竖向、耗时、卡文件与正常关机，失败读实际中英JPEG状态；再覆盖JPEG Only、双卡、连续拍摄和冷启动回放。不能声称8K已在设备跑通。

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
