# Phase One IQ4 功能扩展

本项目为 Phase One IQ4 数码后背增加构图遮罩、JPEG 保存、原厂 Dual EXP 曝光差调节、两张叠加和机内录像，复用后背原厂菜单、Live View 与存储服务。

**当前固件：7.0.9 · 2026-10-12**，P1Linux/IQ **7.00.9**、System **9.00.9**。本版新增约24MP JPEG：从完整 RAW 接入原厂小倍率处理分支，151MP输入目标为 **5660×4245**。4K原厂路径与8K的16块路径保留。完整双构建与主机检查通过；用户在本版交付后报告 **24MP跑通、单次总计9.781秒**。这是[用户实机反馈](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)，实际文件尺寸、画质、设备版本/哈希及连续保存尚未独立核验。

[English overview](docs/README.en.md) · [本版说明](docs/RELEASE_7.0.9.md) · [安装与恢复](deploy/iq4_7.0.9/README.md) · [当前状态](STATUS.md) · [更新日志](docs/CHANGELOG.md) · [构建](BUILD.md)

新开发者或 agent 从[接入指南](docs/AGENT_START_HERE.md)开始，用 `python3 tools/repro/navigate.py --feature jpeg` 查实际源码、连接点与测试。仓库包含自行编写的扩展源码；**原厂应用只有经过版本检查的二进制输入，没有原厂完整源码**。匹配基线是 XFSystem8.02.0 中的 P1Linux6.03.21。安装包仅替换 Linux User 应用，不替换内核、FPGA或XF/XT机身固件；7.x是本项目版本。

## 功能与使用

| 功能 | 操作与范围 |
| --- | --- |
| Ratio Mask／比例遮罩 | LV右侧图标短按开关、蓝点表示开启；长按选比例和透明度。XPan65:24、16:9、3:2、1:1、横向5:4、横向7:6、21:9；辅助线适配遮罩，设置保存，支持放大。仅改变显示。 |
| JPEG | 存储设置→JPEG尺寸选4K、8K或2400万像素；质量100。XQD可选仅IIQ／仅JPEG／IIQ+JPEG，SD主存储、归档、溢出策略联动。同名RAW/JPEG配对删除，独立JPEG与合成图加入回放。 |
| Dual EXP | 原厂Dual Exposure页面的加减控制曝光差，最大+5EV，保留原厂两次拍摄与融合及快门限制。仅JPEG输出时提示改用IIQ/IIQ+JPEG。 |
| 两张叠加 | 第一张作为LV参考，第二张结束一轮；可保存4K合成JPEG，原片按存储格式保留，遮罩优先。IIQ Only可参考叠加，合成保存强制关闭。 |
| 录像 | LV右侧图标开启录像模式，快门开始/停止、录制显示红框。默认XQD，H.264/MP4、764p或480p，无音轨；帧率取决于实际吞吐。 |
| 中文与容量 | 新增菜单、状态、标题跟随相机语言；剩余张数考虑卡路由、保存格式及三种尺寸分别记录的JPEG大小。 |

JPEG Only仍经过正常RAW成像流程；全部必需JPEG成功关闭并发布后，才清理准确属于这次普通拍摄的临时RAW。失败保留RAW，Black Ref与校准文件不进入删除或叠加路径。拍后立即回放的已知原厂4K渲染忙情形由后台重试，大尺寸任意错误不盲目重试。

## 三种JPEG路径

| 菜单 | 处理路径 | 151MP输入目标 |
| --- | --- | --- |
| 4K | 保留原厂JPEG渲染 | 原厂长边3840 |
| 8K | 16个原厂完整倍率RAW ROI，统一取样与拼合 | 7680×5760 |
| 24MP／2400万像素 | 单次完整RAW ROI，原厂≤0.5小倍率处理 | 5660×4245 |

24MP不是放大4K或缩小已生成的8K。实际请求倍率约0.39848；源图长边需至少11320像素，因此约7102长边的Sensor+不进入本分支。输入仍限新拍普通照片中可准确持有的RAW/mono缓存，历史IIQ文件重新加载未接通。两种大图失败都保留RAW，不用小图冒充成功。DE合成固定4K；一轮两张之间不要切JPEG尺寸。

**存储设置→JPEG尺寸→JPEG耗时**显示最后一个8K/24MP任务的来源尺寸及阶段耗时；RAM记录重启清空，4K不会覆盖它。渲染包含RAW解码、缓存和处理，不能把父子项相加。新24MP反馈总计9781ms；按页面顺序映射的渲染请求为6467ms、RAW处理3843ms。用户未逐项提供标签或块数，完整读数与条件缺口见[本次记录](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)。[旧8K记录](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)为43936ms、16块，输出尺寸不同，不能作为同尺寸提速对照。[测量步骤](docs/JPEG_8K_TIMING.md)

原厂RAW位深、黑参考、校准、压缩、像素处理参数和热保护保留；本轮未做动态范围或Black Ref实拍验证。完整原厂分配检查和OOM检测仍生效，容量估算不能证明实际峰值。超时后资源持有到精确消费者完成，未知的应用启动失败恢复仍未验证。

## 构建与验收

7.0.9开发与默认两次完整构建分别重编译170对象、连接86 hooks，7项构建检查通过，逐对象/User/FWP一致。23组正式主机回归含新24MP保存、失败保RAW、旋转、资源清理和配置兼容检查；57项工具测试通过。原厂低倍率分支有61项指令、15窗口/1704字节检查；主机替身没有执行相机RAW处理器。两次构建来自同一macOS arm64源码根的两个新输出目录，非独立克隆或Linux验证。[完整证据](docs/verification_7.0.9/README.md)

[IQ4_7.0.9.fwp](deploy/iq4_7.0.9/IQ4_7.0.9.fwp)：14,327,620字节，SHA-256 `369bb5be8935c3efcff6363b5e84c173ec2392898a15da1bda67660fcfdb5954`。User SHA-256 `3bcf2191b09a81b4320a4d6b5028a5edfc5bdb72b9837fea94736edbd01b33ec`。安装、禁用与正常启动后的回装见[对应说明](deploy/iq4_7.0.9/README.md)。

全尺寸JPEG、LUT、Capture One双文件/无卡JPEG传输、1080p60内录、硬件编码和视频回放未完成；XF所有实体快门未验收，XQD慢Ready原因未查实。[已知边界](docs/KNOWN_ISSUES.md)

## 继续开发与许可

合法取得匹配原厂包后，按[BUILD.md](BUILD.md)执行 `tools/repro/bootstrap.py` 和 `tools/repro/build.py`。当前身份以[release.json](tools/repro/release.json)为准；新功能按[接线范例](docs/ADDING_A_FEATURE.md)、[资源生命周期](docs/RESOURCE_LIFECYCLES.md)与[发布流程](docs/RELEASE_WORKFLOW.md)接入。历史失败保留在[研究记录](docs/RESEARCH_HISTORY.md)，不能把旧实验当作现成能力。

原厂固件、库、SDK、设备备份、私人照片与安全记录不随源码分发。保留OpenH264、libjpeg-turbo及Independent JPEG Group许可原文。项目自有源码目前未另授开源许可证；公开可读不等于授予再分发许可。This software is based in part on the work of the Independent JPEG Group.
