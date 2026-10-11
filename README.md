# Phase One IQ4 功能扩展

本项目为 Phase One IQ4 数码后背增加构图遮罩、JPEG 保存、原厂 Dual EXP 曝光差调节、两张叠加和机内录像，复用后背原厂菜单、Live View 与存储服务。

**当前开发候选：7.0.11 · 2026-10-12**，P1Linux/IQ **7.00.11**、System **9.00.11**。本版修复 JPEG Only／合成 JPEG 冷启动回放补扫的目录参数，以及仅 JPEG 输出时中英文模式提示的截断和布局。JPEG尺寸继续提供 **4K与2400万像素**，质量100，保留7.0.10的24MP像素搬运优化与两尺寸耗时页。151MP输入14204×10652的24MP目标仍为 **5660×4245**。开发与默认完整源码构建及25组主机回归通过；安装物身份以[当前清单](tools/repro/release.json)及[本版证据](docs/verification_7.0.11/README.md)为准，**尚无7.0.11冷启动回放或提示布局的实机验收结果**。

[English overview](docs/README.en.md) · [本版说明](docs/RELEASE_7.0.11.md) · [安装与恢复](deploy/iq4_7.0.11/README.md) · [当前状态](STATUS.md) · [更新日志](docs/CHANGELOG.md) · [构建](BUILD.md) · [JPEG使用与限制](docs/features/jpeg-8k.md) · [耗时测量](docs/JPEG_8K_TIMING.md)

新开发者或 agent 从[接入指南](docs/AGENT_START_HERE.md)开始，用 `python3 tools/repro/navigate.py --feature jpeg` 查实际源码、连接点与测试。仓库包含自行编写的扩展源码；**原厂应用只有经过版本检查的二进制输入，没有原厂完整源码**。匹配基线是 XFSystem8.02.0 中的 P1Linux6.03.21。安装包仅替换 Linux User 应用，不替换内核、FPGA或XF/XT机身固件；7.x是本项目版本。

## 功能与使用

| 功能 | 操作与范围 |
| --- | --- |
| Ratio Mask／比例遮罩 | LV右侧图标短按开关、蓝点表示开启；长按选比例和透明度。XPan65:24、16:9、3:2、1:1、横向5:4、横向7:6、21:9；辅助线适配遮罩，设置保存，支持放大。仅改变显示。 |
| JPEG | 存储设置→JPEG尺寸选4K或2400万像素；质量100。XQD可选仅IIQ／仅JPEG／IIQ+JPEG，SD主存储、归档、溢出策略联动。同名RAW/JPEG配对删除，独立JPEG与合成图加入回放。 |
| Dual EXP | 原厂Dual Exposure页面的加减控制曝光差，最大+5EV，保留原厂两次拍摄与融合及快门限制。仅JPEG输出时提示改用IIQ/IIQ+JPEG。 |
| 两张叠加 | 第一张作为LV参考，第二张结束一轮；可保存4K合成JPEG，原片按存储格式保留，遮罩优先。IIQ Only可参考叠加，合成保存强制关闭。 |
| 录像 | LV右侧图标开启录像模式，快门开始/停止、录制显示红框。默认XQD，H.264/MP4、764p或480p，无音轨；帧率取决于实际吞吐。 |
| 中文与容量 | 新增菜单、状态、标题跟随相机语言；剩余张数考虑卡路由、保存格式及4K/24MP分别记录的JPEG大小。 |

JPEG Only仍经过正常RAW成像流程；全部必需JPEG成功关闭并发布后，才清理准确属于这次普通拍摄的临时RAW。失败保留RAW，Black Ref与校准文件不进入删除或叠加路径。拍后立即回放的已知原厂4K渲染忙情形由后台重试，大尺寸任意错误不盲目重试。

重启回放补扫现在向原厂文件枚举接口传入当前 DCIM 照片目录，不再添加该接口不接受的`/*.*`。文件扩展名筛选仍由扩展完成，卡忙或目录未就绪继续重试；不会扫描全部历史目录。扫描还核对真实搜索句柄与有效目录字符串，失败继续重试。模式提示重排原厂对话框的既有控件，英文三行、中文两行，隐藏无意义的#000页脚，确认和关闭行为保持。实际相机重启、慢卡、换卡与提示显示需要安装本版确认。

## 两种JPEG路径

| 菜单 | 处理路径 | 151MP输入目标 |
| --- | --- | --- |
| 4K | 保留原厂JPEG渲染与保存，新增只读耗时观测 | 原厂长边3840 |
| 24MP／2400万像素 | 单次完整RAW ROI，原厂≤0.5小倍率处理 | 5660×4245 |

24MP实际请求倍率约0.39848；源图长边需至少11320像素，因此约7102长边的Sensor+不进入本分支。输入仍限新拍普通照片中可准确持有的RAW/mono缓存，历史IIQ文件重新加载未接通。失败保留RAW，不用小图冒充24MP成功。DE合成固定4K；一轮两张之间不要切JPEG尺寸。

7.0.10的24MP优化限于已完成原厂处理后的像素搬运：有界NEON打包每个四字节像素的1/2/3号字节，mono按行复制；无旋转结果在完整消费者结束后交换独立像素描述符，省去最终RGB复制。旋转图仍采用有界方向转换。RAW解码、校准、Black Ref、原厂成像算法及JPEG质量100保持原实现，实际提速需要同条件实机测量。

旧v1配置中经完整校验的8K值只读加载为4K；加载时不改写原记录。以后成功保存4K或24MP时才按原子写入和备份流程更新配置。8K退出当前菜单、普通保存和容量策略，历史源码目录与冻结证据保留。

**存储设置→JPEG尺寸→JPEG耗时**显示最近一次普通4K或24MP任务的冻结来源及13行读数，包括新增的RGB/mono打包。4K观测绑定准确的新拍收据和原厂任务，不修改原厂4K像素打包。渲染包含RAW解码、缓存、处理和打包，父子项不能相加；数据只在RAM中，重启清空，切换当前尺寸不改名旧读数。

7.0.9交付后用户报告24MP可运行：总计9781ms、渲染6467ms、解码934ms、缓存216ms、RAW处理3843ms、拼接1058ms、编码2091ms、写卡156ms。读数按当时菜单顺序映射；设备精确身份、原图和连续保存未独立核验。这是[7.0.9反馈](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)，不是当前版本速度或验收结果。历史8K反馈继续保留在[7.0.8记录](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)。

## 构建与验收

7.0.11开发与默认两次完整源码构建各170对象／88 hooks，各7项检查通过，逐对象、User和FWP一致；[双构建记录](docs/verification_7.0.11/SOURCE_BUILD.json)来自同一macOS源码根的两个全新输出目录。[25组正式主机回归](docs/verification_7.0.11/CURRENT_HOST_TESTS.json)和57项工具测试通过，冷扫描真实目录负对照及中英文布局检查覆盖本次修复。精确安装物和哈希见[本版说明](docs/RELEASE_7.0.11.md)。主机替身没有执行原厂RAW像素算法，主机检查不能证明相机图像、速度或Black Ref工作。macOS构建记录也不代表Linux或独立克隆复现。

本版重点待实机确认：已有 JPEG Only 与合成 JPEG 在重启后重新显示；中英文提示完整显示、确认按钮正常。还需24MP画质与方向、连续保存、同条件耗时、4K计时匹配、JPEG Only成功/失败保RAW、双卡、Black Ref与正常关机。手动白平衡仅有[静态接入研究](docs/features/manual-white-balance.md)，未进入固件；全尺寸JPEG、LUT、Capture One双文件/无卡JPEG传输、1080p60内录、硬件编码和视频回放未完成；XF所有实体快门未验收，XQD慢Ready原因未查实。[已知边界](docs/KNOWN_ISSUES.md)

## 继续开发与许可

合法取得匹配原厂包后，按[BUILD.md](BUILD.md)执行 `tools/repro/bootstrap.py` 和 `tools/repro/build.py`。当前身份以[release.json](tools/repro/release.json)为准；新功能按[接线范例](docs/ADDING_A_FEATURE.md)、[资源生命周期](docs/RESOURCE_LIFECYCLES.md)与[发布流程](docs/RELEASE_WORKFLOW.md)接入。历史失败保留在[研究记录](docs/RESEARCH_HISTORY.md)，不能把旧实验当作现成能力。

原厂固件、库、SDK、设备备份、私人照片与安全记录不随源码分发。保留OpenH264、libjpeg-turbo及Independent JPEG Group许可原文。项目自有源码目前未另授开源许可证；公开可读不等于授予再分发许可。This software is based in part on the work of the Independent JPEG Group.
