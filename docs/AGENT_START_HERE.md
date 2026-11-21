# 新开发者与 agent 从这里开始

当前本地7.6.5将收据锁竞争与真实资源未知错误分开。active=4保留已完成JPEG的上下文，原worker等待入口验证线程后继续收尾；不要把BUSY转换为Hold、重做JPEG或直接清pending。[实现](../analysis/firmware/jpeg_retirement_154/README.md)。

当前本地7.6.4将颗粒/光晕移到LV Settings→胶片设定，并保存完整光晕参数。共享存储实现保留颗粒记录兼容。K长按的原厂PopupMenu构造器w3是宽度750，不是标题ID；不能再用错误host标题形参掩盖ABI。[实现与资源边界](../analysis/firmware/film_settings_151/README.md)。


当前本地7.6.3合并LUT库并移除Off / Native遮罩选项，JPEG登记允许原厂缓存节点替换；先读[实现与验证](../analysis/firmware/library_replay_mask_150/README.md)。照片身份来自当前catalog/name/record/node及读文件期间的卡租约；不能重新要求节点地址永久不变，也不能跳过RAW、路径或卡身份验证。设备重启验收待完成。


当前本地7.6.2修复数码变焦平移范围，并加入精确LV LUT缓存。先读[实现与验证](../analysis/firmware/lv_lut_zoom_149/README.md)：不要用仅存储期望偏移的替身冒充原厂clamp；LUT缓存准备只能在导入/设置/恢复路径，LCD绘制不分配。JPEG快照、模型引用、26MiB上限与OOM回退不可绕过。以下7.6.1约束继续有效。

当前本地7.6.1修复录像控制推进及JPEG共享零mask准入。先读[修复依据](../analysis/firmware/review_fixes_148/README.md)。`control_active`是session的原子字段，controller仅在UI线程发布；不能再把录制空闲当成控制事务完成。共享只排除物理卡路由mask，不放宽照片/渲染身份。新增联合异步用例已进入正式runner。

当前本地7.6.0优化JPEG读取／同步回放、等待中卡到IQP的编码副本交接、LUT SIMD、叠加坐标与空闲线程等待。先读[实现和资源边界](../analysis/firmware/system_performance_146/fix_7_6/README.md)及[版本说明](RELEASE7.6.0.md)。新头`share146.h`和实现`share146.inc`由现有router对象编译，没有新增原厂hook。当前身份以release.json为准；设备性能仍未验收。

当前本地7.5.20减少无倒计时FA／Dual EXP绘制的无用对象图校验，仅改`delay_capture_98/tool_ui_107.cpp`。正向路径仍验证完整身份和最新票据，不改原厂等待、RAW或调频。[实现与验证](../analysis/firmware/frame_averaging_145/README.md)。以下是保留功能的开发入口。

当前本地7.5.19加入JPEG胶片颗粒；先读[模块和范围](../tools/firmware/film_grain_143/README.md)及[审查](reviews/2026-10-23-film-grain.md)。7.5.18的光晕保留，二者都不接入LV；颗粒选择持久化，光晕仍为RAM设置。用`navigate.py --feature film-grain`定位接线。以下版本记录供追溯，当前身份以release.json为准。

当前7.5.17修复LUT持久化与菜单异步刷新。`store139.inc`验证配置/色表配对，采用三缓存槽及准确文件隔离；`ui140.inc`复用原厂UI排队事件。新增`test_persistence140.cpp`与`test_ui140.cpp`。另将防闪烁的XF识别收紧为原厂类型0。[审查说明](reviews/2026-10-23-lut.md)。

7.5.16 的 LUT 库和重启恢复在 `cube_lut_133`，新增 `store139.inc` 与原厂菜单可见性检查。先读[使用和范围](features/color-lut.md)。卡文件只读，选中色表缓存到独立 UBIFS 文件；范围／强度只写172字节配置。启动沿原扩展初始化恢复，导入和设置沿原空闲JPEG worker，图像算法不改。历史“RAM-only”说明已由本版取代。

当前7.5.15新增顶部防闪烁状态，源码`antiflicker_status_137`。用`navigate.py --feature antiflicker-status`定位只读设置、状态栏挂接和测试。通过原厂UI排队观察者更新，显示当前快门对应的一个频率：XF蓝色、电子快门黄色。现场布局与颜色待验收。[本版说明](RELEASE7.5.15.md)。

7.5.14加入主界面／图形WB预设页的K长按快捷入口和手动WB恢复默认。实现仍在`manual_white_balance_84`，新增`shortcut_136.inc`，复用现有构造入口；只有界面和本地化对象改变。恢复默认只改5000 K／0草稿，仍需应用。触屏验收待完成。[本版说明](RELEASE7.5.14.md)。

7.5.13加入机内CUBE LUT导入、LV显示与普通／合成／联机JPEG应用，源码在`cube_lut_133`。先读[本版说明](RELEASE7.5.13.md)和[资源合同](../tools/firmware/cube_lut_133/README.md)。表与强度按拍摄冻结、引用计数保留；导入配置为RAM状态，RAW原图及组合回放RAW预览不染色。保留7.5.12数码变焦、独立遮罩开关与7.5.11保存修复。

从7.5.10起按用户要求撤回启动测速与XQD容量优化，不继续该研究，也不重新加入FAT扫描或usefree。启动耗时菜单、后端、12个hooks及两只对象均移除。JPEG Size的传输状态行也删除，但联机后端保留。

保留7.5.6的帧平均外部输入及Sensor+ Dual EXP限制，入口在[capture_input_123](../analysis/firmware/capture_input_123/README.md)和capture_mode_coupling_79。研究旧记录仅供追溯，不是待恢复功能。原厂RAW／Black Ref和原有功能的保护保持。

本页面向没有原研究聊天记录的人。目标是先理解当前产品、复现当前基线，再接入新功能。你不需要读完所有历史目录才能开始。

本项目为 **Phase One IQ4 数码后背**扩展原厂菜单、Live View、JPEG 保存和录像。它包含自行编写的 C/C++/AArch64 连接模块，**不包含原厂完整源码**。完整构建将扩展链接到经过精确版本检查的原厂 Linux User 应用，再生成只替换 User 的 `.fwp`。它不是内核、FPGA 或 XF 机身固件的源码工程。

## 第一轮最短阅读顺序

| 顺序 | 读取内容 | 读完应知道什么 |
| --- | --- | --- |
| 1 | [README](../README.md) 与 [AGENTS](../AGENTS.md) | 产品功能、明确未完成项、用户约束和设备操作边界。 |
| 2 | [STATUS](../STATUS.md) 与 [已知问题](KNOWN_ISSUES.md) | 当前精确版本、哪些结果只有静态或主机验证、下一步待验收什么。 |
| 3 | [BUILD](../BUILD.md) | 工具、合法原厂输入、准备和默认构建命令。 |
| 4 | [HANDOFF](../HANDOFF.md) 与 [开发指南模块地图](DEVELOPMENT.md#当前模块地图) | 当前实现入口、最近改动和不应复活的实验。 |
| 5 | 计划修改的模块 `README`、公开头文件、源码和测试 | 原厂调用、资源所有权、错误与退出条件。 |
| 6 | [接入新功能的实际范例](ADDING_A_FEATURE.md) | 从模块到 hook、构建登记、主机检查和安装物的完整接线。 |

当前发布身份以 [release.json](../tools/repro/release.json) 为准，安装物身份以对应发布目录的 `SHA256SUMS` 为准。不要把本页或聊天中出现的版本号当成构建配置的替代品。

## 当前修复：7.5.4 · 2026-10-18

本次补齐镜像卡超时清理、成功JPEG队列收据、17:6辅助线及1秒技术相机延时，见[版本说明](RELEASE7.5.4.md)和[实现依据](../analysis/firmware/review_fixes_121/README.md)。固件与完整构建身份以当前release.json为准；以下7.5.0段落说明保留的调频与JPEG裁切设计。原厂RAW／Black Ref和其他模式的保护继续保留，实际设备验收尚未完成。

## 当前改动：7.5动态调频持久开关与独立 JPEG 裁切

本轮候选为 **7.5 · 2026-10-17**（包版本7.5.0），P1Linux/IQ **7.05.0**、System **9.05.0**。对象、hooks、主机检查数量及精确产物身份以当前清单和[验证记录](verification_7.5.0/README.md)的实际结果为准；尚未完成的检查不视为通过，机内行为仍待验收。

7.5（包版本7.5.0，P1Linux/IQ7.05.0、System9.05.0，2026-10-17）见 [power-policy](../tools/firmware/power_policy_117/README.md)：系统设置→动态调频仅保留中英文开／关，UBIFS独立配置只保存选择，首次默认关闭。每次启动重新读取硬件策略，原可见频率快照仍只在RAM；原厂JPEG worker已绑定后的首次等待独立恢复选择，不依赖菜单或插卡。独立诊断采样线程与读数页已删除；启用策略每秒只读取一次CPU和I/O等待增量，已在工作频率且资源忙时跳过整份频率元数据扫描。多档慢降快升、原厂Working／PL／GTH与扩展租约共同准入保持。长曝光、Dual EXP、帧平均、Black Ref及图像消费者在原工作前恢复性能并持有租约，异步晚消费者未退场不提前释放。恢复失败不等于已恢复性能，源检查／主机通过不等于实机省电。[本版说明](RELEASE7.5.0.md)。

透视校正已复核原厂时点：对应照片的姿态在拍摄准备阶段、完整拍摄计划之前冻结，普通RAW入队时复制到卡／联机共享收据；后续JPEG处理不读当前LV角度。菜单的拍摄俯仰属于最近开始JPEG处理的照片，新拍排队时暂留上一张。没有独立姿态采样时间戳，不能承诺精确曝光瞬间。此次不改校正算法，见[核查](../analysis/firmware/perspective_capture_119/README.md)。

[使用说明](features/jpeg-crop.md)与[模块合同](../tools/firmware/jpeg_crop_112/README.md)描述独立 JPEG Crop：Storage Setup → JPEG Size → JPEG Crop，关闭、八种固定比例和“跟随比例遮罩”。默认仍关闭，跟随需选一次；4K／24MP 是裁切前渲染尺寸，按输出方向居中裁、不放大，RAW完整。固定比例与Ratio Mask独立；Follow读取当前生效的遮罩开关／比例，关闭时解析为完整JPEG，不读取透明度或remembered比例。遮罩保存失败不撤销已生效的显示选择，Follow也使用该active值；不能以保存结果判断当前画幅。普通JPEG先透视校正再裁切；两张叠加的参考与混合保持全幅，最终合成按第二张冻结的裁切设置编码。每张普通照片自己的快照不因后续修改而变化。

```sh
python3 tools/repro/navigate.py --feature jpeg-crop --json
```

按这条路径阅读即可，无需先遍历旧JPEG实验：

| 环节 | 当前入口与责任 |
| --- | --- |
| 菜单与持久化 | `localization_70/jpeg_menu.c` 挂接原JPEG尺寸菜单；`jpeg_crop_112/settings.c` 是新对象196，使用独立配置和原子保存／备份；`settings.h` 定义公开接口。 |
| 设置与拍摄快照 | `capture_capacity_70/storage_runtime.cpp` 提供忙时保护的get/set和启动加载；`jpeg_only_retire_75/receipt.cpp` 冻结每张裁切策略，结构在`stock_new_raw_receipt_55/receipt.h`。 |
| 跟随来源 | `src/display/ratio_mask_menu.h`声明`iq4_f1_mode_get_01()`，`localization_70/ratio_menu.c`以单次Acquire原子读取返回当前active mode，UI用Release发布。`storage_runtime.cpp::receipt_policy`在入队时把配置9解析成0..8，card／tether与第二张DE都消费冻结后的具体值。 |
| 几何与缓冲 | `jpeg_crop_112/crop.h` 共享中心裁切与有界RGB行复制；方向已经归一化的输出图不能再套一次传感器方向；9不得进入几何、像素处理或拍摄收据。 |
| 卡保存与两张合成 | `capture_capacity_70/storage_runtime.cpp` 在普通JPEG透视处理后裁切；`derived_prepare74` 在全幅合成后、编码前使用第二张策略。普通裁切缓冲在派生合成启动前释放。 |
| 联机 | `tether_jpeg_97/router.cpp`／`render.cpp` 沿用同一普通拍摄策略，在独立持有的RGB上先透视、后裁切，再编码发送。 |
| 回归 | 裁切几何／配置用例、JPEG菜单、拍摄收据、卡与DE保存、联机router/render用例均由导航映射到正式runner。 |

IIQ+JPEG同名回放可能仍使用原厂RAW节点、显示完整RAW；这不表示实际JPG未裁切。JPEG Only独立节点使用裁后尺寸。不要为了让配对回放看起来裁切而修改RAW内容、原厂尺寸或拍摄身份。完整RAW、Black Ref、保存失败保RAW、取消和迟到消费者的所有权条件都必须保留。

降级到7.1.18前，先成功保存两个不同旧值（如Off再16:9）以轮换current和backup，再选择所需旧值。仅重复同值不轮换backup；旧版本对含9的未知记录拒绝覆盖，不得删除原件来绕过检查。

保留7.1.17的无卡联机修复：已经结束的卡保存记录不再阻挡输出格式切换；原厂Dual EXP／帧平均互斥根据稳定读取的全局格式意图判断，无卡JPEG Only也受限制。物理卡路由仍由原存储策略决定，不能用意图替代实际卡存在性；未知或不一致的设置保持未知。

### 必须保留的待命行为

保留[7.1.16待命模式入口与关机提示](RELEASE_7.1.16.md)。Always On 的**菜单选择**包括内部有效态1和LV暂停态2：两种状态都禁止进入原厂Dual EXP／帧平均，也拦截普通LV拍照快门；录像仍交给既有控制器开始／停止，不能因新增守卫丢失停止或已消费按下事件的释放。显示隐藏仍使用有效态，不能把所有状态判断改为同一个谓词。退出LV后的真实清理、重新准入与恢复协议不改。

先读`capture_mode_coupling_79`的工具入口、`f4_shutter_control_64`的触屏／XT输入和`analysis/firmware/standby_lv_input_109/`。关机改动见`analysis/firmware/standby_shutdown_109/`：只有扩展延后退出、原厂待保存计数为零时才抑制错误的保存进度页；不伪造清理完成，不跳过真实RAW／JPEG保存、热保护或原厂关机。用户已确认7.1.15三项显示修复正常；7.1.16设备行为仍待确认，精确构建证据见[本版验证](verification_7.1.16/README.md)。

### 较早改动的阅读线索

以下按当时的实现保留研究背景；其中7.1.10“LV普通快门仍可操作”的输入政策已由上面的7.1.16选择态守卫取代，不应恢复旧行为。

7.1.14变更为[7.1.14延迟入口与原厂工具耦合](RELEASE_7.1.14.md)。先读`analysis/firmware/delay_shortpress_107/`、`delay_tools_107/`和`delay_tools_cancel_107/`：主界面短按Toggle在Show之前，必须在精确已注册DTO/UI线程范围消费该事件，短按／长按共用数值Apply编辑页。两工具原本已进入TechCam delay，`tool_ui_107`只读真实XI计时票据，在Dual按钮／FA可见进度label显示，通过原TimeToCapture订阅／dirty链刷新，不能新建第二timer。FA首帧precommit的Stop／Abort先请求同代取消，并由UI动作立即发准确nativeFAAbort；XI随后清理原timer／Remote／晚事件，必要时重试Abort通知。原FA恢复线程／500ms流程、已commit及已有帧Stop保留，禁止伪造完成或重置RAW/Ready。当前候选未实机验收。

保留[7.1.13快门前景绘制](RELEASE_7.1.13.md)。用户报告7.1.12图标／计数仍持续，旧两个formatterhooks已撤回为原厂。`low_latency_preparation_96/timer_ui.cpp`与`draw_wrappers.S`在原厂`UiBoolButton`底图绘制后按实际active103和精确parent／child／state／Delay身份跳过前景，不再依赖短暂请求／bodypolicy。异常保留原厂绘制；不写UI计时缓存、DTO或采集timer。有效Always On的普通／长曝光overlay也隐藏，Black Ref3／Original／真实Delay／LV暂停原生。先读`analysis/firmware/standby_draw_106/`和待命模块，区分原厂构造／draw模型、生产桥接与实机结果；100px共享底图资源的像素效果未确认。当前候选未实机验收。

保留7.1.12延迟快捷入口和取消：取消仅在原厂TechCam倒计时票据内由owner计时事件处理，使用代次／原子到期提交及迟到事件记录，不能全局清capture、Ready、RAW或Black Ref。

保留[7.1.11竖拍透视JPEG保存](RELEASE_7.1.11.md)。`jpeg_only_retire_75/receipt.cpp`在RAW入队时只冻结本张俯仰和配置，不能读尚未由PhotoManager初始化的`node+0x70`；方向在原厂目录节点准备完成后按异步对象／原厂锁合同冻结一次，卡与联机重试沿用该身份。先读`analysis/firmware/portrait_jpeg_save_104/`和[透视模块](../tools/firmware/perspective_90/README.md)。24MP已完成私有渲染后的native7不是IFM繁忙；完整fence和覆盖成立才终止，失败保RAW且精确退pending，迟到消费者保持隔离。超出可校正范围只回退为明确未校正的普通JPEG，不能将身份／保存失败泛化为成功。当前候选未实机验收。

保留[7.1.10退出LV恢复待命](RELEASE_7.1.10.md)。先读`analysis/firmware/standby_lv_resume_103/REVIEW.md`及待命模块：内部mode0为Original、1为有效Always On、2为LV暂停，公开选择把1／2都显示为Always On，UI状态2显示Paused in LV／实时取景中暂停，同步诊断保留内部mode2；输入守卫必须用有效状态而不是菜单选择，LV快门／录像不能被拦截。只有准确LV请求创建可恢复暂停；真实Done／空闲退休、八项LV状态关闭、全套环境核对后以CAS和新代次恢复一次。Off／原厂UIAbort／关机／非LV错误不得恢复，不清原厂LV历史字节；没有同时LV＋机械待命能力。

保留[7.1.9待命快门秒数显示](RELEASE_7.1.9.md)。先读[待命模块](../tools/firmware/low_latency_preparation_96/README.md)及`analysis/firmware/standby_animation_102/`：采集等待谓词`iq4_standby_waiting_96()`仍按DoneFlushing结束；新显示谓词`iq4_standby_display_body_102()`按精确自有普通body结束，不能合并或仅用模式值替代。只隐藏原厂CaptureExposing秒数，包括该状态的初段实际曝光；静态快门图标、LongExposing、Black Ref、Delay及Original保留。旧适配器的原厂构造／计时模拟能通过，因此7.1.8现场唯一原因没有确证；本版待实机显示与持续同步验收。

保留[7.1.8透视校正竖拍](RELEASE_7.1.8.md)与[7.1.7卡维护](RELEASE_7.1.7.md)。`navigate.py --feature perspective-guide`定位冻结拍摄方向、upright RGB几何、原始LV坐标映射和失败pending协议；原件角度／方向证据在`analysis/firmware/perspective_portrait_101/`。俯仰不是sensor-x Euler角，竖拍不能交换pitch与roll或再旋转已旋转RGB。卡维护入口为`xqd_format_100/`，保持只退出扩展自有资源的合同。两项实机验收状态仍以当前记录为准。

先读[手动白平衡合同](features/manual-white-balance.md)：原Custom3枚举7显示Manual／手动，当前WB图标显示K。LV已有WB入口与IQ Settings各持有独立原厂菜单树，共用草稿／后端。色温2500–10000 K、步进10／50／100 K；色调−30至+30、步进0.1／0.5／1，按原厂内部−1000位移尺度映射，不承诺其他软件刻度等价。加减和长按不写设置，Apply经原厂SettingsHandlers队列执行，待设置事务完成并核对当前WB及Custom3的RAM读回。正在应用、已应用和失败要区分；已应用没有存储确认或重启持久化证明。写入前必须成功创建不可覆盖的私有原值快照。单色、未知或表不可用显示不可用，保留原厂WB控件。实现为 `tools/firmware/manual_white_balance_84/`，实际生产连接须用recipes、spec与本版链接收据交叉核对。

普通JPEG仍仅4K/24MP（扩展值0/2），8K退役；经完整校验的旧v1值1只读加载为4K，后续成功setter才原子保存并备份。24MP一次完整RAW ROI走原厂小倍率，14204×10652目标5660×4245，长边≥11320准入，Sensor+及历史IIQ重新加载不支持。

冷启动补扫接口先stat/opendir目录，不能传入带`/*.*`的路径；JPEG筛选由扩展负责。旧测试替身曾错误接受通配符并掩盖实机失败。本版需先读[冷启动扫描依据](../analysis/firmware/jpeg_cold_scan_83/README.md)和[冷启动补扫唤醒说明](../analysis/firmware/jpeg_cold_wakeup_87/README.md)；实现是`stock_jpeg_gallery_55/cold_scan.inc`，实际接入源为`double_exposure_gallery_78/gallery.cpp`。核对真实枚举合同、搜索句柄、有效目录字符串、重试和范围。格式限制提示见`capture_mode_coupling_79`；使用原厂800×480逻辑canvas重排既有控件、显式换行并隐藏空错误编号，原厂RAW模式门控与确认关闭事件保持。

7.0.10加入的优化保留：24MP的有界RGBA字节1/2/3打包、mono行复制及完整consumer fence后的无旋转描述符交换；旋转不走交换捷径。4K原厂像素packer、RAW解码、校准、Black Ref、native processing和质量100保持。JPEG耗时13行含RGB/mono打包，最近普通4K/24MP结果冻结mode；4K用准确新拍收据/原厂job只读匹配。渲染包含解码/缓存/处理/打包，父子项不能相加。

7.0.9交付后用户报告24MP跑通、总计9.781秒，见[历史反馈](verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)；设备精确hash、原图和连续保存未独立确认。这不是当前版本速度或完整持久验收，本轮agent未连接设备。当前接口和失败边界见[模块](../tools/firmware/jpeg_8k_80/README.md)、[JPEG说明](features/jpeg-8k.md)与[计时指南](JPEG_8K_TIMING.md)。

先用只读导航缩小阅读范围，它不需要原厂包或编译器：

```sh
python3 tools/repro/navigate.py --list
python3 tools/repro/navigate.py --feature manual-white-balance
python3 tools/repro/navigate.py --feature jpeg
python3 tools/repro/navigate.py --feature jpeg-crop
python3 tools/repro/navigate.py --feature output-policy --json
```

工具从当前 recipes、连接 spec 和正式测试清单生成对象、hook 和测试映射；不会执行显示的命令。共享缓冲/线程/卡资源见 [生命周期图](RESOURCE_LIFECYCLES.md)，开发完成后的冻结、默认复建和交付见 [发布工作流](RELEASE_WORKFLOW.md)。

需要追查失败路线时再读 [研究历史](RESEARCH_HISTORY.md)；其中早期50%、Sensor+、24MP与1080p试验是历史结论；7.0.9的新24MP小倍率分支另有独立证据，不自动复活旧实验。

## 第一次运行：先得到可信基线

在源码根目录执行。首先确认工作区和分支，再运行不依赖原厂固件的基础测试：

```sh
git status --short
git log -1 --oneline
sh src/core/build_host.sh
sh src/display/build_host.sh
```

需要 Python 3.12+、POSIX shell、C11/C++17 编译器和 `ar`。当前完整构建在 macOS arm64 上有记录；Linux 尚未实际验证。主机架构和相机 AArch64 目标架构是两回事。

合法取得匹配的原厂包之后，准备输入、运行当前功能检查，并在未修改源码时完成默认构建：

```sh
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tests/run_current.py
python3 tools/repro/build.py --jobs 4
```

`/path/to/XFSystem8.02.0.fwp` 是你本机原件路径，不是仓库附带文件。准备工具会校验和提取原厂 User、容器与必要库，并准备固定版本 Zig/OpenH264 依赖；已有 Zig 可以按 `BUILD.md` 指定。源码构建不要求相机或 CameraSDK。SDK 仅在另行开展主机联机诊断时需要，不能代替固件内部接口定位。

原厂基线固定为 **XFSystem 8.02.0 / P1Linux 6.03.21**：

| 输入 | SHA-256 |
| --- | --- |
| 原厂 FWP | `3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252` |
| 包内 FWR | `a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300` |
| 原厂 User | `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb` |

没有原件时可以继续基础库和独立算法研究；不能宣称完整固件构建成功。哈希、原指令或依赖不符时停止对应构建，保留具体错误。不要用旧 `.o`、旧 User、安装包或跳过检查来“补齐”基线。

构建拒绝已存在的输出目录。需要复建时，先保存要保留的证据，仅清理明确由该命令生成的目录；不要删除原厂输入、设备备份或已经发布的验证记录。

## 判断一段源码是否真的进入固件

仓库里有生产代码、基础库、测试与保留的研究资料。**目录编号表示引入阶段，不是新旧优先级。** 判断当前实现时交叉检查：

1. [recipes.json](../tools/repro/recipes.json)：哪些源码被编译、使用什么编译参数、依赖哪些头文件。
2. [production_spec.json](../tools/repro/production_spec.json)：哪些扩展符号连接到原厂调用、导入了哪些原厂接口。
3. 当前实际构建的 `COMPILE.json`、`SOURCE_LOCK.json`、链接报告和包身份：代码是否编译并连接到本次安装物。
4. [STATUS](../STATUS.md)、[能力记录](../evidence/CAPABILITIES.json) 和版本验证目录：结论属于哪一级，是否经过当前版本设备验收。

`production_spec.json` 中的历史对象路径是连接角色与来源记录；构建驱动用本次源码编译的对象替换它们。不要直接从这些路径寻找旧对象作为构建输入。

| 当前可继续修改的机内实现 | 还不能据此声称完成的功能 |
| --- | --- |
| 拍摄后JPEG俯仰校正、Manual／手动WB原厂Custom3后端及两处UI、Ratio Mask、辅助线、原厂 Dual EXP 曝光差、XQD/SD 4K/24MP JPEG 与存储联动、两张叠加及合成 JPEG、764p/480p H.264 MP4、中文/容量显示。具体入口见模块地图。 | `src/core` 的原有LUT、重采样库仍为主机原型；机内CUBE由独立`cube_lut_133`实现。历史IIQ/全部格式的大尺寸JPEG未接入；24MP新拍缓存路径有独立范围和待验收条件；旧8K已退出当前生产入口。 |
| JPEG Only 成功发布后清理本次临时 RAW；回放与 JPEG worker 的重试/登记；RAW 模式与输出格式限制。 | Capture One 收到原厂 IIQ，不代表新增 JPEG 联机通知/下载或无卡 JPEG 输出已适配。 |
| 原厂 RAW 与 Black Ref 流程保留，主机检查覆盖拍摄分类和删除条件。 | 主机模拟不能证明当前相机动态范围、Black Ref 实拍或某个 XF 实体快门路径已经验收。 |

7.0.2 的发布资料记录了 18 组主机回归和同一源码根两次全新输出构建。它们不等于独立源码克隆、Linux 构建或本版设备验收。历史 7.0 的三个源码目录复现仍属于 7.0。

## 新任务的第一份研究结果应包含什么

先形成一份具体、可审核的判断，再扩大实现：

- **用户要的行为**：入口、短按/长按、拍摄与回放行为、保存格式、卡路由、配置是否跨重启保留。尚未明确的部分应显式注明。
- **复用对象**：当前生产模块和原厂后端；如果已有主机算法，说明缺的是哪段机内连接。
- **原厂调用证据**：原件 SHA-256、调用位置和变更前指令、参数/寄存器、对象类型、返回值、资源归属以及退出路径。地址未知就写未知，不照搬其他相机项目。
- **影响范围**：普通 RAW、Black Ref、JPEG、叠加、录像、回放和正常关机中哪些共享资源或事件可能受影响。
- **验证和交付**：已完成的基线检查、必要失败路径、构建产物、待设备确认项。每项结论标明静态、主机、临时实机或持久验收。

这份结果可以写成提交内的研究说明或在现有文档中更新，不要求创建新的编号目录或空模板。源码、原指令检查和测试应能支持其中的结论。

## 不能从旧研究推导出的授权

新 agent 应遵守当前用户需求，不能继续旧聊天中的部署、PIN 操作或试验。首次手动WB设备测试前应另外导出XFSystem.set并记录原Custom3；回装旧固件不会自动撤销原厂WB设置，私有快照也不等于已验证的设备恢复。离线分析与主机构建可以并行；相机控制、连接和部署只能由一个已授权执行者串行执行。

设备写入前必须有对应原件备份并说明恢复路线。正常启动后可回装原厂包，不等于应用不能启动时也能独立恢复。当前独立失败恢复未验证；不要把安装包编译成功说成已具备完整恢复保障。校准、密钥、安全记录和不可逆写入不属于普通功能开发。

不发布原厂组件、SDK、私人照片、设备备份、安全记录、个人绝对路径。第三方许可原文保留。每次新功能应使用新版本和新证据，不覆盖旧验收记录。

下一步读 [接入范例](ADDING_A_FEATURE.md)、[资源与兼容性说明](DEVELOPMENT.md#兼容性重点) 和 [发布工作流](RELEASE_WORKFLOW.md)。

当前调频实现入口：`python3 tools/repro/navigate.py --feature power-policy`。`power_diagnostics_116`是保留的源码目录名称，当前只提供开关UI、策略所需CPU采样和活动观察；它不再创建独立调试采样线程或显示功耗读数。任务观察不是全局休眠准入，实际温度与瓦数仍需设备测量。
