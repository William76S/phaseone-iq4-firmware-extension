# Phase One IQ4 功能扩展

本项目为 Phase One IQ4 数码后背增加外接机械快门待命模式、手动白平衡、构图遮罩、JPEG 保存、原厂 Dual EXP 曝光差调节、两张叠加和机内录像，复用后背原厂菜单、Live View 与存储服务。

**当前测试版：7.1.12 · 2026-10-15**，P1Linux/IQ **7.01.12**、System **9.01.12**。修复拍摄主界面Delay Capture快捷入口空页，补齐Always On快门数字DTO的独立秒数绘制路径；原厂TechCam倒计时等待中再短按快门可取消。保留竖拍透视JPEG、LV退出恢复Always On及所有既有功能。本版显示、取消、正常拍摄和关机待实机确认。[本版步骤](docs/RELEASE_7.1.12.md)。

[7.1.12固件](deploy/iq4_7.1.12/IQ4_7.1.12.fwp) · [English overview](docs/README.en.md) · [本版说明](docs/RELEASE_7.1.12.md) · [安装与恢复](deploy/iq4_7.1.12/README.md) · [当前状态](STATUS.md) · [更新日志](docs/CHANGELOG.md) · [构建](BUILD.md) · [手动白平衡](docs/features/manual-white-balance.md) · [JPEG使用与限制](docs/features/jpeg-8k.md) · [耗时测量](docs/JPEG_8K_TIMING.md)

新开发者或 agent 从[接入指南](docs/AGENT_START_HERE.md)开始，用 `python3 tools/repro/navigate.py --feature jpeg` 查实际源码、连接点与测试。仓库包含自行编写的扩展源码；**原厂应用只有经过版本检查的二进制输入，没有原厂完整源码**。匹配基线是 XFSystem8.02.0 中的 P1Linux6.03.21。安装包仅替换 Linux User 应用，不替换内核、FPGA或XF/XT机身固件；7.x是本项目版本。

## 功能与使用

**原厂 8.03.3 兼容性：** 已离线比较实际包；IQ4 的 18 个非 User 组件及 XF 固件与本项目基线字节相同，User 和 XShutter Code 有变化。现有扩展会覆盖新版 User，不能当成“保留 8.03.3 后再添加功能”。该混合组合未实机验证；构建仍须使用指定 8.02.0 原件。[对比证据及移植范围](analysis/firmware/baseline_803_95/README.md)

| 功能 | 操作与范围 |
| --- | --- |
| Delay Capture／延迟拍摄（测试） | 原LV属性与相机／技术相机入口改为同页数值编辑：关／1–30秒，短按1秒、长按重复，Apply才应用。拍摄主界面快捷入口共用编辑器；2–30秒倒计时等待中再短按同一快门请求取消，到期已提交不能撤回曝光。退出不自动写入；不改XShutter独立延迟。[操作与降级](docs/features/delay-capture.md) |
| Standby Mode／待命模式（测试） | Camera → Standby Mode，选择 Original／原版或 Always On／总是待命；重启回到 Original。仅准入非 XF、电子快门关闭的普通外接机械快门同步；成功拍摄及原厂清理完成后自动准备下一次。进入LV暂时暂停并保留选择，退出LV并完成清理后自动恢复；LV期间仍可操作原厂快门／录像。切回 Original 停止待命及自动再准备，已触发照片继续原厂读出和所需 Black Ref。读出、黑参考或再次准备期间的触发不保证接收。[范围与接口](tools/firmware/low_latency_preparation_96/README.md) |
| 透视校正（测试） | LV左侧建筑图标短按开关、长按设置焦距；普通新拍4K/24MP JPEG按本张照片俯仰自动拉正，不校正滚转。150MP横拍／竖拍／倒置、零移轴；超出可校正范围保存未校正JPEG并显示状态，原RAW及DE合成图不改。设置仅本次开机有效。[范围与接口](tools/firmware/perspective_90/README.md) |
| Manual／手动白平衡 | LV左侧原有WB入口或IQ Settings→White Balance→Manual／手动。Temperature／色温2500–10000 K、步进10／50／100 K；Tint／色调−30至+30、步进0.1／0.5／1。先编辑草稿，再按Apply／应用。原Custom3选项显示为手动，当前WB图标在该模式显示K。仅支持具有有效原厂转换表的彩色传感器。 |
| 吸管数值读取 | 白平衡设置→选择时：当前值获取；显示上一次取样的近似色温、色调和来源。自动保存关闭也可读取；换预设或Manual不改该记录，重启清空。 |
| Ratio Mask／比例遮罩 | LV右侧图标短按开关、蓝点表示开启；长按选比例和透明度。XPan65:24、16:9、3:2、1:1、横向5:4、横向7:6、21:9、17:6；辅助线适配遮罩，设置保存，支持放大。仅改变显示。 |
| JPEG | 存储设置→JPEG尺寸选4K或2400万像素；质量100。XQD可选仅IIQ／仅JPEG／IIQ+JPEG，SD主存储、归档、溢出策略联动。同名RAW/JPEG配对删除，独立JPEG与合成图加入回放。 |
| JPEG 联机（测试） | 普通新拍照片按 IIQ Only／JPEG Only／IIQ+JPEG 走原厂 IQP 通道；4K／24MP，支持不依赖存储卡的渲染。存储设置→JPEG尺寸→联机传输显示状态；7.0.28空命名模板下一次4K IIQ+JPEG自动入库和显示通过；原非空模板仍有后缀问题，其他组合待测。[接口与边界](tools/firmware/tether_jpeg_97/README.md) |
| Dual EXP | 原厂Dual Exposure页面的加减控制曝光差，最大+5EV，保留原厂两帧采集与融合；初始帧保留原厂范围，长帧不再套扩展的1秒上限。仅JPEG输出时提示改用IIQ/IIQ+JPEG。 |
| 两张叠加 | 第一张作为LV参考，第二张结束一轮；可按JPEG尺寸保存4K或24MP合成JPEG，原片按存储格式保留，遮罩优先。IIQ Only可参考叠加，合成保存强制关闭。 |
| 录像 | LV右侧图标开启录像模式，快门开始/停止、录制显示红框。默认XQD，H.264/MP4、764p或480p，无音轨；帧率取决于实际吞吐。 |
| 旋律试播（测试） | 主菜单→系统设置→旋律试播。三首短单音旋律、停止与状态；退出或原厂警告中断，开机不创建播放器线程。不是音乐文件播放器，实际声音待听测。 |
| 中文与容量 | 新增菜单、状态、标题跟随相机语言；剩余张数考虑卡路由、保存格式及4K/24MP分别记录的JPEG大小。 |

打开原厂白平衡设置页后，进入与WB模式选择控件并列的Manual／手动子页。模式列表中的Manual只选择原Custom3槽，不会自动打开数值页；在子页编辑并点“应用”会同时选择手动模式。

7.0.13设备照片证实手动白平衡父页已出现，但数值页空白。原因是文本使用了原厂不支持的字体ID0，且数值框架本身不创建触屏箭头。7.0.14显式选择有效字体并加入原厂箭头控件；实际机内显示、操作和白平衡输出仍待本版验收。

吸管“选择时：自动保存为”只保留自定义1、2；若旧目标为手动，需选一次自定义1或2才恢复预设自动保存，期间不会覆盖Manual。

两个手动白平衡入口共用一份草稿和原厂后端；加减和长按只编辑草稿，按Apply／应用才向原厂SettingsHandlers队列提交一次设置请求。等待Applying...／正在应用结束；当前WB与Custom3在队列中完成设置并通过RAM读回后才显示Applied／已应用，这不证明存储确认或重启保存。写入前必须成功保留不可覆盖的私有Custom3原值快照；备份、转换或后端验证失败时不显示已应用。色调刻度按原厂内部偏移换算，不承诺与Capture One或其他品牌同值等效。源码沿原厂设置链路把结果用于LV、后续JPEG及新拍RAW的白平衡记录，RAW像素、Black Ref和校准流程保持；这些下游效果和重启保存仍需实机确认。[使用与验收范围](docs/features/manual-white-balance.md)

JPEG Only仍经过正常RAW成像流程；全部必需JPEG成功关闭并发布后，才清理准确属于这次普通拍摄的临时RAW。失败保留RAW，Black Ref与校准文件不进入删除或叠加路径。拍后立即回放的已知原厂4K渲染忙情形由后台重试，大尺寸任意错误不盲目重试。

**Capture One 16.7.7.19 已知问题：** 7.0.28 在 Capture One 16.7.7.19 的一次 **4K、IIQ+JPEG、空命名模板**实测已自动保存、入库并显示 IIQ 和 JPG，JPEG为3840×2880。此前使用 `Name and Camera Counter` 时，主机将有效JPEG强制命名为`.iiq`导致入库失败；这个非空模板问题仍存在。 [定位证据](analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md)

已通过一次实拍的临时主机兼容设置：在 Capture One 当前会话的 Next Capture Naming 中清空 Format，Sample 显示 `EmptyName`。新照片实际生成 `EmptyName.IIQ` 和 `EmptyName.JPG`，两张缩略图自动入库，JPG可显示；用户反馈未报错。代价是基础命名变为 `EmptyName`。恢复原命名可选 `Name and Camera Counter`，但该设置下JPEG后缀覆盖问题仍未修复。未更换或重建固件；连续拍摄、JPEG Only、24MP、无卡及断线恢复尚未验收。

联机传输与卡保存共用本张拍摄快照：入队冻结格式、尺寸、俯仰与透视配置，目录节点准备完成后只冻结一次方向；IIQ Only 保持原厂传输，JPEG Only 失败不改发 IIQ，IIQ+JPEG 分别确认两个文件。没有有效设置快照时暂停该照片的联机传输，不擅自改用 RAW。卡保存仍独立遵循原有发布与临时 RAW 清理条件。联机确认只证明原厂传输队列接收，不证明 Capture One 已解码、写入磁盘或显示；无卡未传出的照片可能只有 RAM 副本。

本次桌面读卡器导入检查中，选中 JPEG 文件类型后，19 张真实 JPG 均可识别；旧样本缺少 Exif 拍摄日期，不能据此称为格式不支持。7.0.28 为普通新拍卡存及联机 JPG 增加拍摄日期、实际尺寸和方向，日期取自拍摄记录而非导出时间；旧文件不改写。独立 DE 合成图的联机发送、通过相机 USB 枚举历史单独 JPG 尚未接入，读卡器导入是另一条路径。

重启回放补扫现在向原厂文件枚举接口传入当前 DCIM 照片目录，不再添加该接口不接受的`/*.*`。文件扩展名筛选仍由扩展完成，卡忙或目录未就绪继续重试；不会扫描全部历史目录。扫描还核对真实搜索句柄与有效目录字符串，失败继续重试。模式提示重排原厂对话框的既有控件，英文三行、中文两行，隐藏无意义的#000页脚，确认和关闭行为保持。实际相机重启、慢卡、换卡与提示显示需要安装本版确认。

## 两种JPEG路径

| 菜单 | 处理路径 | 151MP输入目标 |
| --- | --- | --- |
| 4K | 卡保存保留原厂JPEG渲染与保存，新增只读耗时观测 | 原厂长边3840 |
| 24MP／2400万像素 | 单次完整RAW ROI，原厂≤0.5小倍率处理 | 5660×4245 |

联机 4K／24MP 使用独立请求持有同一张完整 RAW 缓存，并与卡渲染串行取得原厂图像接口；不要求先生成卡上的 IIQ。独立编码器不占用卡 JPEG 任务的编码实例，卡和联机同时保存可能产生两次渲染，尚无实机速度数据。

24MP实际请求倍率约0.39848；源图长边需至少11320像素，因此约7102长边的Sensor+不进入本分支。输入仍限新拍普通照片中可准确持有的RAW/mono缓存，历史IIQ文件重新加载未接通。失败保留RAW，不用小图冒充24MP成功。DE合成跟随4K/24MP选择，直接使用两张同尺寸RGB，不放大4K；一轮两张之间不要切JPEG尺寸。尺寸不匹配时不输出合成图，普通照片按原策略保存。

7.0.10的24MP优化限于已完成原厂处理后的像素搬运：有界NEON打包每个四字节像素的1/2/3号字节，mono按行复制；无旋转结果在完整消费者结束后交换独立像素描述符，省去最终RGB复制。旋转图仍采用有界方向转换。RAW解码、校准、Black Ref、原厂成像算法及JPEG质量100保持原实现，实际提速需要同条件实机测量。

旧v1配置中经完整校验的8K值只读加载为4K；加载时不改写原记录。以后成功保存4K或24MP时才按原子写入和备份流程更新配置。8K退出当前菜单、普通保存和容量策略，历史源码目录与冻结证据保留。

**存储设置→JPEG尺寸→JPEG耗时**显示最近一次普通4K或24MP任务的冻结来源及13行读数，包括新增的RGB/mono打包。4K观测绑定准确的新拍收据和原厂任务，不修改原厂4K像素打包。渲染包含RAW解码、缓存、处理和打包，父子项不能相加；数据只在RAM中，重启清空，切换当前尺寸不改名旧读数。

7.0.9交付后用户报告24MP可运行：总计9781ms、渲染6467ms、解码934ms、缓存216ms、RAW处理3843ms、拼接1058ms、编码2091ms、写卡156ms。读数按当时菜单顺序映射；设备精确身份、原图和连续保存未独立核验。这是[7.0.9反馈](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)，不是当前版本速度或验收结果。历史8K反馈继续保留在[7.0.8记录](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)。

## 构建与验收

本版[验证目录](docs/verification_7.1.12/README.md)记录本轮冻结后的静态、主机与完整源码构建结果；对象数、hooks、User/FWP大小和哈希以[release.json](tools/repro/release.json)及对应收据为准。手动白平衡检查分别覆盖转换、Custom3后端、私有快照和两个原厂UI入口，保留冷扫描真实目录负对照、中英文提示及既有功能回归。主机替身没有执行原厂RAW像素算法或相机白平衡处理，不能证明相机图像、速度、Black Ref或重启持久化。macOS同一源码根两次输出也不代表Linux或独立克隆复现。

7.1实测有首次触发进入十秒流程、闲置后再次需要两次触发的问题。7.1.1修正普通IIQ16 Extended和Sensor+被误拒；后续用户确认首次单次触发可拍，但静置会退出Always On。7.1.2新增诊断将退出定位为普通计划首项6被误拒，7.1.3补齐该精确计划，之后用户报告Always On已工作，但等待计时与Original有问题。7.1.4修正退出清理和等待显示，但7.1.8实测仍出现累加秒数；7.1.9扩大到原厂CaptureExposing持续的自有主体阶段，静态快门图标保留，实机显示待确认。**本版完整设备验证仍待完成**。没有证据证明是固定一分钟的强制休眠。

待命模式仍需验收LV进出自动恢复、持续等待、再次准备间隔、切回 Original、原厂 Black Ref、正常关机及温度／耗电。Delay Capture显示、实际延迟与重启保存仍待确认；7.0.28的一次联机结果不代替当前版本回归。后续验证空命名模板下连续IIQ+JPEG，再验收4K JPEG Only、24MP、无卡及断线重连；分别检查协议状态、电脑目录文件和实际可打开的图像。两个白平衡入口与K图标、中英文数值控件、Apply后的LV变化、4K/24MP JPEG、新拍IIQ的拍摄白平衡读回、自动／预设／手动互切及重启保存仍待确认。还需检查 JPEG Only与合成JPEG重启回放、中英文模式提示、24MP画质与方向、连续保存、同条件耗时、4K计时匹配、JPEG Only成功/失败保RAW、双卡及Black Ref。全尺寸JPEG、LUT、独立DE合成图联机发送、历史单独JPG的相机USB枚举、1080p60内录、硬件编码和视频回放未完成；XF所有实体快门未验收，XQD慢Ready原因未查实。[已知边界](docs/KNOWN_ISSUES.md)

## 继续开发与许可

合法取得匹配原厂包后，按[BUILD.md](BUILD.md)执行 `tools/repro/bootstrap.py` 和 `tools/repro/build.py`。当前身份以[release.json](tools/repro/release.json)为准；新功能按[接线范例](docs/ADDING_A_FEATURE.md)、[资源生命周期](docs/RESOURCE_LIFECYCLES.md)与[发布流程](docs/RELEASE_WORKFLOW.md)接入。历史失败保留在[研究记录](docs/RESEARCH_HISTORY.md)，不能把旧实验当作现成能力。

原厂固件、库、SDK、设备备份、私人照片与安全记录不随源码分发。保留OpenH264、libjpeg-turbo及Independent JPEG Group许可原文。项目自有源码目前未另授开源许可证；公开可读不等于授予再分发许可。This software is based in part on the work of the Independent JPEG Group.
