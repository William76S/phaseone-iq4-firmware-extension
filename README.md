# Phase One IQ4 功能扩展

这个项目为 Phase One IQ4 数码后背增加构图遮罩、4K JPEG 保存、曝光差调节、双重曝光叠加和机内录像。功能接入后背的原厂菜单、Live View 和存储服务，尽量保留原有的拍摄体验。

**当前修订：7.0.2 · 2026-10-11**。机内显示 P1Linux **7.00.2**、IQ **7.00.2**、System **9.00.2**。本轮修复拍后立即进入回放导致 JPEG 被跳过的问题，并让保存格式与原厂 RAW 模式、两张叠加正确联动；源码构建和主机检查已通过，本版机内验收待完成，详见 [STATUS.md](STATUS.md)。

[English overview](docs/README.en.md) · [安装与校验](deploy/iq4_7.0.2/README.md) · [使用说明](docs/RELEASE_7.0.2.md) · [更新日志](docs/CHANGELOG.md) · [构建说明](BUILD.md) · [开发指南](docs/DEVELOPMENT.md) · [研究过程与取舍](docs/RESEARCH_HISTORY.md)

**第一次接手开发：**从 [新开发者与 agent 接入指南](docs/AGENT_START_HERE.md) 开始。随后用[功能导航工具](tools/repro/README.md)找到生产源码、hooks 与测试，按[真实接入范例](docs/ADDING_A_FEATURE.md)、[资源生命周期](docs/RESOURCE_LIFECYCLES.md)和[发布工作流](docs/RELEASE_WORKFLOW.md)继续开发。无需读完全部历史目录，也无需原研究聊天记录。

## 项目如何工作

IQ4 的原厂固件由多个组件组成。本项目修改的是后背运行在 Linux 上的 **User 应用**，其中包括菜单、显示和部分拍摄流程的协调代码。原厂应用没有完整源码公开，因此我们编写扩展模块，再将它们链接到经过版本和原指令检查的原厂应用中。

发布的 `.fwp` 是相机原厂更新程序可读取的安装包。本项目的包只携带修改后的 User 应用，所以比包含内核、文件系统、FPGA 和机身固件的完整原厂更新包小。7.x 为本项目的版本号，不代表 Phase One 官方发布了同名版本。

精确原厂基线为 **XFSystem 8.02.0 中的 P1Linux 6.03.21**。补丁不应套用到不同原件上；构建程序必须先检查 SHA-256 和每个修改位置的原字节。

## 当前功能

| 功能 | 使用与范围 |
| --- | --- |
| 比例遮罩 | LV 右侧图标短按开关，开启显示蓝点；长按选择比例和透明度。支持 XPan 65:24、16:9、3:2、1:1、横向 5:4、横向 7:6、21:9；构图辅助线适配遮罩，配置保存，支持 LV 放大。只改变显示。 |
| 4K JPEG | 复用原厂 JPEG 渲染。XQD 可选 IIQ Only、JPEG Only、IIQ+JPEG；SD 的主存储、归档和溢出策略联动。质量为 100；删除照片时处理同名 RAW/JPEG。 |
| Dual EXP | 在原厂 Dual Exposure 页面用加减按钮调整曝光差，最大 +5 EV。继续使用原厂两次拍摄和融合流程，长曝光受已有快门条件及 1 秒上限约束。仅 JPEG 时提示改用 IIQ/IIQ+JPEG。 |
| 叠加双重曝光 | 两张一轮：第一张拍完作为 LV 参考，第二张拍完结束。可保存 4K 合成 JPEG，加入机内回放。原片按存储格式保留，比例遮罩优先显示；IIQ Only 可用参考叠加，强制关闭合成 JPEG 保存。 |
| 机内录像 | LV 右侧图标切换录像模式，快门开始和停止，录制时显示红框。默认 XQD，H.264/MP4，无音轨，可选 764p 或 480p；帧率取决于实际处理速度。 |
| 容量与中文界面 | 剩余拍摄张数考虑 JPEG 保存模式和卡路由；新增菜单、状态和三个 LV 设置页面标题跟随相机语言。 |

Dual EXP 是原厂多次曝光融合，叠加双重曝光是本项目的两张照片合成；两者是不同功能。JPEG Only 仍经过正常 RAW 成像流程，JPEG 成功保存后才清理该次拍摄的临时 RAW，失败时保留 RAW。

## 保存格式与拍摄模式

| 最终输出 | 普通拍摄 | 原厂帧平均 / Dual EXP | 两张 LV 叠加 | 保存叠加合成 JPEG |
| --- | --- | --- | --- | --- |
| IIQ Only | IIQ | 可用 | 可用 | 强制关闭 |
| JPEG Only | 4K JPEG | 提示选择 IIQ 或 IIQ+JPEG | 可用 | 可开启 |
| IIQ+JPEG | IIQ 与 4K JPEG | 可用 | 可用 | 可开启 |

规则按当前卡与存储策略的稳定快照判断，适用于 XQD、SD 主存储和 SD Only。原厂 RAW 模式页面已经打开时，先退出再改 JPEG Only；Black Ref 仍走原厂维护流程。拍后立即进入回放时，暂时渲染忙不会清除 JPEG 待保存任务，由原厂后台重试；保存失败仍保留 RAW。这些新行为的实机验收待完成。

## 已知边界

更大尺寸的 JPEG、LUT、Capture One 同时传输 IIQ+JPEG（包括无卡 JPEG 传输）、1080p60 内录均未提供。当前 IIQ+JPEG 设置控制存储卡保存；原厂 IIQ 联机路径仍保留，卡上生成的 JPEG 尚未接入主机通知/下载/确认链。曾尝试的 50%、Sensor+ 和 24MP JPEG 路径已撤回。录像目前使用 CPU 编码，没有已验证的专用硬件编码接口。

用户确认过 JPEG 与 `DExxxxxx.JPG` 合成文件在卡上仍存在，但重启后从机内回放列表消失。静态分析确认，原厂 JPEG 扫描只把 JPEG 附加到同名 IIQ；扩展原先的一次启动补扫遇到卡忙或目录尚未就绪便会漏登记。7.0.1 在回放接口绑定成功后，借助原厂 JPEG 工作线程的空闲时间补扫当前 DCIM 照片目录，并在原厂存储路由重新扫描后请求恢复登记。卡忙或缺目录保留重试机会，缺卡时等待后续原厂事件；不会扫描全部历史目录，也不承诺大图库立即全部列出。XQD 长时间忙可能延迟 SD 补扫。本版冷启动、换卡与双卡实机验收仍待完成。

7.0 的容量显示、中文与标题曾通过静态和主机检查。此前用户确认过多个功能可以在 IQ4 上工作，这不等于当前版本的所有卡组合、旋转状态、XF 实体快门和长期录制都已经验收。RAW 动态范围和 Black Ref 的实际回归仍需设备测试。详见[已知问题](docs/KNOWN_ISSUES.md)。

## 从源码构建和继续开发

仓库提供扩展源码、测试、构建入口和开发约束；原厂固件、SDK、设备备份和私人照片不随源码分发。完整固件构建需要合法取得并匹配哈希的原厂输入。构建入口为 `tools/repro/bootstrap.py` 和 `tools/repro/build.py`；默认构建跟随 `tools/repro/release.json` 的 7.0.2 基线。本轮在同一源码目录的两个全新输出目录完成开发与默认构建，全部 167 个对象重编译，逐对象、User 与 FWP 一致；[18 组主机回归](docs/verification_7.0.2/CURRENT_HOST_TESTS.json)全部通过。记录见 [SOURCE_BUILD.json](docs/verification_7.0.2/SOURCE_BUILD.json)，输入与命令见 [BUILD.md](BUILD.md)。

历史 **7.0 源码构建修订** 去除旧对象中的个人调试路径，曾在 macOS arm64 的三个不同源码目录重编译全部 166 个对象，User 与 FWP 逐字节一致。该结果只适用于 7.0，原哈希与验证资料继续保留；不能当作当前版本已在独立源码克隆中复现或已通过设备验收的证据。

其他开发者或 agent 应按[接入指南](docs/AGENT_START_HERE.md)的最短顺序阅读。源码导航从当前清单动态生成，开发构建可预览并冻结为新的默认基线，再完整复建及归集交付证据；这些工具不连接相机、不自动发布。文档说明如何证明修改有效，以及哪些历史尝试不能当作已实现功能。

This project extends the IQ4's proprietary Linux User application with source-built modules. It is not the original camera firmware source. See the build guide for the exact stock input, reproducibility status, and device-validation limits.

## 许可

保留 OpenH264、libjpeg-turbo 和 Independent JPEG Group 的第三方声明及许可原文。项目自有源码目前未另授开源许可证；公开可读与授予再分发许可是不同事项。This software is based in part on the work of the Independent JPEG Group.

仓库结构和清理范围见[结构说明](docs/REPOSITORY_LAYOUT.md)。早期尝试已整理成[研究记录](docs/RESEARCH_HISTORY.md)，保留方法、证据边界和撤回原因，便于未参与过项目的开发者继续研究。
