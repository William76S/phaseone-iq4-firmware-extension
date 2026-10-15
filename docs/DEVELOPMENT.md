# 继续开发 IQ4 功能

首次接手先读 [AGENT_START_HERE](AGENT_START_HERE.md)。用 `python3 tools/repro/navigate.py --feature ID --json` 将功能定位到当前源码、recipe、hooks 和正式测试；完整接线看 [ADDING_A_FEATURE](ADDING_A_FEATURE.md)，共享资源看 [RESOURCE_LIFECYCLES](RESOURCE_LIFECYCLES.md)，冻结与交付看 [RELEASE_WORKFLOW](RELEASE_WORKFLOW.md)。

## 架构与修改范围

IQ4 后背运行 Linux。原厂 **User 应用**负责菜单、显示、拍摄协调和存储等服务，并调用底层驱动、图像处理和硬件接口。我们没有原厂完整源码；仓库里的 C/C++/AArch64 汇编是自行编写的扩展和连接适配代码。

构建从指定原厂 User 开始，检查原函数和调用位置，再加入编译出的扩展。**Hook** 指在明确的原指令位置将调用转到扩展；**pin** 指扩展使用接口前核对的原厂指令字节；这些词不指相机安全码。**ABI** 是参数、寄存器、对象布局和异常处理约定。版本或原字节不符时，应拒绝连接而不是尝试运行。

`.fwp` 是外层更新包，`.fwr` 是其中的固件容器，User 是容器中的应用。发布包只替换 User，底层内核、FPGA 和 XF/XT 机身固件保持原组件。具体能力必须以调用证据和设备测试确认，不能从 SoC 名称或其他相机的行为推断。

## 当前模块地图

旋律试播使用`tools/firmware/melody_99/`；原厂接口／初始化证据见`analysis/firmware/melody_99/`。`navigate.py --feature melody`列实际源、11个新增hooks和正式测试。共享关闭／返回窗口必须保留准确分支校验。

目录编号表示研究阶段，有些旧名字仍作为源码引用存在。判断是否进入固件应查看当前构建清单，而不是选择编号最大的文件夹。下表给出功能的阅读入口，构建清单负责列出实际全部成员。

| 功能 | 源码入口 | 关注点 |
| --- | --- | --- |
| 卡格式化兼容 | `tools/firmware/xqd_format_100/`、`capture_capacity_70/storage_runtime.cpp`、`low_latency_preparation_96/runtime.cpp` | 原厂确认／执行两阶段、维护 gate、JPEG 原子冻结、真实待命取消／Done、失败恢复及 worker 侧媒体重置。 |
| 机械快门待命 | `tools/firmware/low_latency_preparation_96/`、`tools/firmware/standby_trace_99/` | 模式准入、原厂计划与曝光阶段配对、外部同步等待、RAW+Done完成收据、取消和停止原因。 |
| 延迟拍摄 | `tools/firmware/delay_capture_98/` | 关／1–30秒草稿编辑、Apply提交、原厂计时与取消。 |
| JPEG联机 | `tools/firmware/tether_jpeg_97/`、`tools/firmware/jpeg_metadata_97/` | 卡与联机共享拍摄快照、独立渲染/编码资源、IQP发送及ACK；主机保存必须单独确认。 |
| JPEG俯仰校正 | `tools/firmware/perspective_90/`、`tools/firmware/jpeg_only_retire_75/receipt.cpp`、`tools/firmware/capture_capacity_70/storage_runtime.cpp` | 拍摄角度/开关/焦距冻结、独立RGB重采样、原厂JPEG编码前接入；RAW和滚转不改。 |
| 手动白平衡与吸管读数 | `tools/firmware/manual_white_balance_84/`、`analysis/firmware/wb_pick_readout_88/` | 原厂Custom3后端、两处菜单、步进、Apply队列及实际取样记录。 |
| 比例遮罩 | `tools/firmware/ratio_landscape_78/`、`tools/firmware/ratio_grid_77/`、`src/runtime/ratio_mask_settings.c` | 有效构图区域、LV 放大和配置保存；只修改显示。 |
| Dual EXP | `src/display/dual_exposure.cpp` | 原厂曝光差配置、两次拍摄与融合、快门上限、按钮对齐；实际连接成员以构建清单为准。 |
| JPEG 与存储 | `tools/firmware/jpeg_8k_80/`、`tools/firmware/jpeg_24_opt_82/pack.h`、`tools/firmware/capture_capacity_70/storage_runtime.cpp`、`tools/firmware/stock_storage_router_55/`、`tools/firmware/jpeg_only_retire_75/` | 4K原厂渲染及只读计时、24MP小倍率与有界打包、完整consumer fence后无旋转描述符交换、卡策略和成功发布后清理。 |
| 格式与拍摄模式联动 | `tools/firmware/capture_mode_coupling_79/`、`tools/firmware/jpeg_replay_retry_79/` | 稳定读取最终输出、RAW模式入口、已有页面下改格式、回放占用渲染资源的重试。 |
| 同名删除 | `tools/firmware/jpeg_pair_delete_61/` | RAW 与 JPEG 的文件名/目录身份、删除失败和卡所有权。 |
| 叠加双重曝光 | `tools/firmware/double_exposure_74/`、`tools/firmware/double_exposure_capture_74/`、`tools/firmware/double_exposure_core_75/` | 两张一轮、第一张参考、第二张合成、原片保留和模式互斥。 |
| JPEG与合成图回放 | `tools/firmware/stock_jpeg_gallery_55/cold_scan.inc`、`tools/firmware/double_exposure_gallery_78/gallery.cpp` | 当前目录枚举、真实搜索句柄、有效字符串身份、分批登记、缩略图与初始解码、放大路径。 |
| 视频 | `tools/firmware/f4_video_clean_77/encoder.cpp`、同目录的 UI/适配器、`tools/firmware/f4_h264_mp4_67/`、`tools/firmware/f4_shutter_control_64/` | 当前编码实现在77目录，67保留其接口；未合成源帧、快门事件、编码吞吐、时间戳、写卡和关闭。 |
| 拍摄容量显示 | `tools/firmware/capture_capacity_70/` | JPEG 大小预算、实际卡路由；仅修改估计显示，不改变原厂拍摄准入。 |
| 中文与标题 | `tools/firmware/localization_70/` | Language 切换、文本资源、字形覆盖、原厂其他文本回退。 |
| RAW/Black Ref 检查 | `tools/firmware/raw_safety_70/test_black_ref.cpp` | 原厂算法保留、拍摄类型排除、临时 RAW 删除的成功条件。 |
| 构建与包装 | `tools/repro/`；原指令检查使用 `tools/firmware/major_release_70/verify_pins.py` | 源编译、原字节检查、链接与安装包身份。 |

部分入口依赖相邻模块；不要把上表当作可以单独复制的完整文件列表。`src/core/` 和 `src/display/` 是可在主机运行的基础组件，不是原厂 RAW 解码器或完整相机替代实现。

其中 `.cube` 解析/插值在 `src/core` 主机原型中，未进入当前生产 recipes。当前录像入口只接受640×480和1024×764/768；4K延时需要新的、经验证的离线编码接入。普通新拍JPEG已接原厂IQP联机链，但卡发布、IQP ACK与Capture One实际保存是不同事件。7.0.28仅一次空命名模板的4K IIQ+JPEG自动收片通过；其他组合及当前版本仍待测。[联机接口与限制](../tools/firmware/tether_jpeg_97/README.md)。未知接口保持未实现，不用现有控件或显示 API 代替早期开机动画、提示音、RAW回放色温或镜头对焦接口。

历史 7.0 源码构建修订将旧 OpenH264 对象中的个人调试目录映射为相对路径。该版新旧 User 已核实仅扩展校验区域内 59 字节不同，macOS arm64 的三个独立源码目录重编译全部 166 个对象，逐对象、User 和 FWP 一致；记录保存在 `docs/verification_7.0/`。

当前发布身份以[release.json](../tools/repro/release.json)和[STATUS](../STATUS.md)为准，版本证据从STATUS进入。7.1.4完成185对象双构建、123 hooks与1272原件窗口检查，以及46组正式主机回归、61项工具检查；[本版记录](verification_7.1.4/README.md)区分原厂指令模拟、主机替身与待设备确认项。同一源码根双构建不是独立克隆或Linux验证。Dual EXP长帧边界沿用7.0.25修正，见[依据](../analysis/firmware/dual_exposure_limits_93/README.md)；7.0.24用户JPEG拉正成功仍记为历史反馈。

冷启动补扫的原厂文件枚举合同是目录而非通配符路径：FindFirst先stat/opendir，不能传`目录/*.*`。扩展负责候选扩展名筛选。检查不能再用默许通配符的替身；应在真实目录或严格目录替身上验证旧调用失败、当前调用成功。补扫仍在原厂JPEG线程空闲时运行，卡忙/目录未就绪保留重试，只扫描当前照片目录。搜索句柄不存在时即使FindFirst返回非零也保留重试；只比较有效目录字符串及终止NUL，不依赖其后内存。实现由`double_exposure_gallery_78/gallery.cpp`接入`stock_jpeg_gallery_55/cold_scan.inc`，原厂与负对照依据见[jpeg_cold_scan_83](../analysis/firmware/jpeg_cold_scan_83/README.md)。中英文模式限制提示复用原厂800×480逻辑canvas，重新定位既有panel／label／128×128确认目标，显式换行并隐藏空错误编号；不重复attach、不改变RAW模式准入和原关闭事件。

普通JPEG生产尺寸只接受0=4K和2=24MP；旧v1合法值1只读归一为4K，启动不重写，后续成功setter才原子保存并备份。24MP一次完整RAW ROI走原厂≤0.5小倍率，14204×10652目标5660×4245，源长边至少11320，Sensor+和历史IIQ加载不支持。私有请求、原厂完成反算尺寸、独立RGB/mono和源引用共同校验；失败保RAW、超时晚到保留资源到完整consumer退出。

7.0.10仅在24MP优化有界RGBA字节1/2/3提取、mono行复制及完整fence后无旋转RGB描述符交换；旋转不走交换，RAW解码/校准/Black Ref/native processing/质量100不变，原厂4Kpacker不替换。JPEG耗时13行含RGB/灰度转换，最近普通4K/24MP结果冻结mode；4K只读观测准确新拍收据和原厂job，foreign/replay排除。原件合同见[jpeg_24_native_81](../analysis/firmware/jpeg_24_native_81/README.md)，所有权见[RESOURCE_LIFECYCLES](RESOURCE_LIFECYCLES.md)。DE合成自7.0.26起跟随4K/24MP选择，使用两张同尺寸RGB；尺寸不符或失败不输出合成图，不能放大4K冒充24MP。

7.0.2 的 JPEG 重试只接受原厂 4K 在进入 RGB 编码前返回的 7，且要求未发布、JPEG任务的原厂source/output租用已释放、拍摄/目录身份仍相同。原厂后台定时任务会重新发现保留的 pending 项；不要自行加线程、忙等或把所有错误当成可重试。RAW 删除仍由独立的成功发布收据决定。

最终格式通过当前原厂存储绑定、卡存在状态和 SD 策略的稳定快照判断。仅 JPEG 时拒绝进入原厂帧平均和 Dual EXP；RAW 模式已经打开时，先退出再切 JPEG Only。Black Ref 不参与这个模式门控。自定义两张叠加允许仅 RAW 参考预览，但仅 RAW 下不得创建合成 JPEG。

## 开发一个改动

1. 在干净目录完成现有版本构建和主机检查，保存基线产物身份。
2. 确定当前实际生效的实现与原厂接口。定位调用者、参数、对象所有权、错误返回和退出路线。
3. 选择最小需要的修改，保留原厂处理服务。显示功能无需接入 RAW 像素流程；文件功能必须尊重卡租用和发布顺序。
4. 编译修改后的源码并生成新清单。验证所有旧指令、接口布局、分支与异常展开；不要通过放宽 pin 掩盖版本错误。
5. 针对行为和失败路径运行主机检查。真实像素、传感器时序、卡写入与硬件按键仍要在设备上验证。
6. 更新状态、使用说明、变更日志和收据，说明验证属于哪一层。

如果要提高录像帧率，应分别测量源帧到达、颜色转换、编码、写卡和主线程占用。当前 CPU 编码瓶颈是测量结果，不能据此宣称硬件无编码器；发现专用接口后仍要证明它能接受所需格式、持续编码并正确释放资源。

## 兼容性重点

Black Ref 是相机的黑参考校准流程，不能当成普通照片参加 JPEG Only 删除或双重曝光配对。保留原厂 RAW 位深、校正、压缩、动态范围处理和热保护；静态保持这些代码不能替代实际动态范围或黑参考测试。

JPEG、叠加和录像会共享图像、存储和快门资源，应检查开始/停止、模式切换、卡缺失/满卡/移除、发布失败、重启首张和正常关机。Ratio Mask 优先决定构图显示区域；它不能烧录到 RAW、普通 JPEG 或视频里。

IQ4 接 XF 的后背应用与机身 UI 是不同组件。本包可以描述它匹配的 IQ4 型号，但 XF 实体快门事件与机身控制仍需专门测试。不要把 XT 已工作的按键路径当作 XF 已验收。

## 验证层级

| 层级 | 能证明什么 | 不能替代什么 |
| --- | --- | --- |
| 静态分析 | 版本、指令、调用、对象布局和修改范围 | 运行行为与硬件能力 |
| 主机验证 | 算法、模拟端口、异常与清理条件、包装一致性 | 实际传感器、卡和相机 UI |
| 临时实机 | 某个精确版本在设备上短期运行 | 冷启动保存、长期稳定与完整恢复 |
| 持久验收 | 安装、重启、实际功能与对应恢复路线 | 未测试的卡/机身/格式组合 |

记录真实新帧和时间戳，不能把容器标称帧率或 HDMI 60Hz 当作传感器 60fps。每项结论标明版本和产物 SHA-256。

运行 `python3 tests/run_current.py` 检查当前模块的主机回归；使用 Python 3.12+。结果保存在 `build/current-host-tests/RESULTS.json`，主机模拟端口不能当作设备验收。

隐私清理曾重写 Git 历史。持有清理前克隆的开发者先保存自有改动再重新克隆，不要把旧历史或旧个人路径合并回来。旧版本的发布身份、设备反馈与验证记录作为历史保留，不应重写为当前验收。

## 设备与发布

公开仓库不附私人照片、设备备份、安全记录或原厂组件。构建从合法取得的匹配原件开始。设备操作须有明确授权，并由唯一执行者串行完成。

写入前备份对应文件/配置，明确正常回装与应用启动失败时的独立恢复各自是否已验证。缺少对应原件或恢复不明时暂停该写入，继续离线工作。安全码、密钥、校准与不可逆写入不能被当作普通功能调试。
