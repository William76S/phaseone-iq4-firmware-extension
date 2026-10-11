# 8K JPEG 候选：完整 RAW 的原厂 ROI 渲染

本模块尝试把普通拍摄的 JPEG 从既有 4K 扩展到 **长边 7680 像素**。相机菜单名称为 **8K**，保持原图宽高比例，横向与纵向按原厂 orientation 处理。它不表示全尺寸 JPEG，也不固定输出 7680×4320；例如 14204×10652 输入的目标是 7680×5760，短边按整数像素向上取整。

**当前是待实机验收的实现。** 静态接口证据、主机替身测试和真实 JPEG 解码主机测试分别证明不同事项；没有当前候选在 IQ4 上成功完成 8K 渲染、发布和重启回放的验收记录。精确安装物版本与哈希由发布时的 [release.json](../../repro/release.json) 和相应交付目录确定，源码目录名不是固件版本。

当前修复候选 **7.0.6（2026-10-11）**，机内P1Linux/IQ **7.00.6**、System **9.00.6**。最新7.0.5反馈“8K文件来源未接通”对应来源阶段9/原因7，在submit入队前拒绝；不证明原厂实际读取文件失败。此前7.0.3/4失败观察和修正保持历史含义。本版两次完整源码构建、静态和主机回归已通过，精确安装物身份见[发布说明](../../../docs/RELEASE_7.0.6.md)，尚无本版设备结果。

## 7.0.6 的双来源与缓存选择

原厂producer构造的请求可以同时有`+0x38`文件loader和`+0x40`缓存RAW。consumer优先loader；7.0.5却把任何非空loader当成不支持，在入队前拒绝，即使相同请求RAW已匹配节点缓存。最新反馈只证明这一前置拒绝，不证明已经走到原厂文件读取或四ROI渲染。

本版先核对现有RAW/mono slots，取得并保持精确wrapper租约，验证两包与RAW blob/非零字节数，不通过getter凭空制造文件缓存。每块submit复查缓存身份，只把私有Request的`+0x38`改成0，`+0x40`/节点身份沿用。原Request不变，producer的局部loader继续原厂close/unlock，未借入loader不由扩展释放，迟到消费者也不能使用已结束的producer loader。

主机fixture默认BOTH，并另外测试cache-only；native端口先按实际r38/r40选择来源，再取得额外RAW/mono消费租约和reader。RAW/mono包分离，getter从各wrapper读真实指针，不再无条件返回全局健康包。file-only、缺mono/包/blob拒绝在入队前；原Request逐字节比较、loader各块清理spy、late/fence与foreign4K检查保留。异常中的RAII仅模拟该host端口的synthetic完成，不证明真实native异常landing释放什么。

## 7.0.5 的照片身份与矩形契约修正

原厂 `node+0xdc` 保存photo ID，catalog index是当前图库槽位，不能把两者当同一个编号。请求身份必须跟随照片节点的真实photo ID，同时保留用于查节点/缓存的index。旧fixture让编号与索引恰好相等，掩盖了真实请求的区别。

完整输入矩形也不是可随意写成 `{0,0,W,H}` 的原厂请求值。原厂调用 `457cf0/487e98` 构造并变换矩形，其0角端点范围为W−1/H−1。新准入用原生接口和返回的24字节矩形布局核对，不能因其不等于W/H就拒绝有效请求，也不能据此把输出JPEG目标缩小一像素。

原厂 **Request 是X/Y顺序，consumer转换后的Settings才是Y/X**。旧private Request提前使用了Settings顺序；第一块原点X=Y=0看不出问题，第二/第三块原点不同就必然失配。7.0.5在提交、匹配与consumer输入间明确区分坐标契约，保持四块的完整覆盖和全局取样相位。

旧主机fixture直接填写合法矩形/Settings，并将几何变换简化为复制，不能验证上述原厂构造链。7.0.5当时的新替身区分图库索引42与照片编号4242，也接受有效编号0；按原厂W−1/H−1端点、半像素+6取整和边界夹取模拟转换，并检查Request的X/Y转为Settings的Y/X。相同新用例使旧7.0.4提交aa21e18确定性SIGABRT，新实现通过。已确认代码错误不证明用户每次失败的首个分支；来源原因6同时用于提交与像素前检查，仍需本版实际状态和输入上下文验证。

## 7.0.4 的 RAW 输入对象修正

静态复核发现，`495094` 返回的是完整 **RAW 数据包**，不是 decoded pixel view。7.0.3 把包的 `+0x14/+0x50` 误读为解码图像的高度和 stride；相同偏移只对原厂另行构造的临时像素视图有此含义。旧主机替身又人为填入了视图数值，因此没有覆盖真实对象布局。这种前置检查足以误拒有效输入，但仍需用新版本的具体状态验证用户那次失败的实际分支。

修复删除这两个字段的误读，在原厂已经初始化的 `RenderEngine+0x1a8` reader 上调用六个原厂 getter：

| 内容 | 元数据 key | getter |
| --- | --- | --- |
| 完整宽度 / 高度 | `0x108 / 0x109` | `0x943378 / 0x9431f8` |
| 裁切起点 x / y | `0x10a / 0x10b` | `0x943078 / 0x9437f8` |
| 有效宽度 / 高度 | `0x10c / 0x10d` | `0x943978 / 0x943c88` |

原厂 `9227b0 → 922170` 临时 decoded view 的内部样本为 16 bit。容量预算按 `max(full, crop+active)` 的物理宽高计算，行跨度为 `align32(physicalWidth*2)`，再乘物理高度；扩展使用 64 bit 检查加法、对齐和乘法。这个内部解码布局不改变用户选择的 IIQ 格式或位深，也不是按压缩 IIQ 文件长度估算内存。证据入口见 [原厂接口分析](../../../analysis/firmware/jpeg_7680_80/native_reviewer/README.md) 与 [资源分析](../../../analysis/firmware/jpeg_7680_80/resource/README.md)。

错误状态和原因作为一个原子 stage/detail 记录，保留第一个失败原因；后续清理不会把它覆盖成另一个笼统错误。主机用例把 RAW 数据包、reader 和 decoded view 分成三个对象，让包的错误偏移含非法视图值，检查成功路径不读取它们；菜单测试覆盖八种具体原因、中文/英文切换、未知原因回退与不同错误阶段的隔离。仍使用四个 ROI、独立像素区和原厂有界 JPEG 编码，不扩大历史文件输入范围。

## 为什么采用 ROI 拼合

原厂完整 RAW 渲染后再缩放到 8K 的路径存在，但已定位的固定渲染工作区与 JPEG 输出缓冲不足以直接承载该组合。仅增加尺寸枚举或提高编码器范围检查不能解决容量问题。[资源分析](../../../analysis/firmware/jpeg_7680_80/resource/README.md) 给出准确原件、地址、容量和生命周期证据。

候选从 **完整 RAW 输入**调用原厂局部 ROI 渲染，分四个区域处理，以全局坐标取样相位拼成独立拥有的 8K RGB，再交给既有 JPEG 编码与卡发布路径。原厂负责 RAW 解码及图像处理；扩展负责请求约束、独立像素区、拼合和完成检查。它不把 4K JPEG 或 thumbnail 放大，也不把相邻 RAW 区域当作互不相关的照片。

最终 RGB、单块 RGB/mono、取消标志和节点/RAW 引用都有自己的生命周期。只有精确请求匹配、实际原厂消费者已完成，且目标像素覆盖完整时，结果才进入普通 JPEG 编码。超时不等于原厂 worker 已停止；迟到消费者的资源保留到对应完成边界，不能为了恢复按钮而提前释放。

原厂 JPEG 编码保留。8K 的内联 JPEG 目标区容量为 **100 MiB**；原厂 memory destination 的满缓冲回调会分配更大的区，而外层编码接口只返回字节数，不返回新指针。因此候选仅对准确属于本次 8K 的 destination 替换满缓冲回调，满时使用已核对的原厂 `setjmp`/`longjmp` 错误路线销毁 compressor 并返回 0，不增长目标区、不发布部分 JPEG。该回调只使用 POD 数据，不分配、不持锁，不能把有析构需求的 C++ 局部对象带过 `longjmp`。4K 与 DE 合成的不同输出区继续调用原厂设置接口。这些边界由 [原厂调用检查器](../../../analysis/firmware/jpeg_7680_80/native_reviewer/verify_native.py) 和主机回调场景检查，不是当前 8K 的设备编码成功证明。

## 接入与阅读入口

| 文件 | 职责 |
| --- | --- |
| [render.h](render.h)、[render.cpp](render.cpp) | 8K 工作准入、原厂请求连接、owner/generation 验证、像素拼合、容量受限的原厂编码目标和归还。 |
| [geometry.h](geometry.h) | 原比例尺寸与全局取样坐标；生产长边为 7680。 |
| [size_settings.h](size_settings.h)、[size_settings.c](size_settings.c) | 独立尺寸配置，choice 0=4K，1=8K。 |
| [JPEG 菜单](../localization_70/jpeg_menu.c)、[语言目录](../localization_70/catalog.def) | 原厂菜单控件、实际选择勾选、质量与状态。 |
| [存储运行期](../capture_capacity_70/storage_runtime.cpp) | 冻结每张照片的尺寸策略，调用 begin/native job/end，编码与卡发布。 |
| [RAW 收据](../jpeg_only_retire_75/receipt.cpp) | 普通拍摄身份、输出策略与成功后 JPEG Only 原件清理。 |
| [容量估算](../capture_capacity_70/runtime.cpp) | 4K/8K 分别记录 JPEG 大小观测；未知时使用保守预算。 |
| [downsample.h](downsample.h)、[downsample.c](downsample.c) | 为既有两张叠加准备独立 4K 输入，不修改普通 8K 或 RAW。 |

原厂绑定是 **P1Linux 6.03.21**，完整 User SHA-256 为 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。这里的地址、布局与 ABI 不能用于其他原厂版本，也不能用于 XF 机身、其他相机或主机执行。新增连接应按 [功能接入指南](../../../docs/ADDING_A_FEATURE.md) 登记原字节、pins、recipe、连接符号和主机用例，并按 [发布流程](../../../docs/RELEASE_WORKFLOW.md) 冻结实际产物。

## 当前边界与失败行为

- **输入只限已存在且可精确保留完整RAW/mono缓存的普通新拍。** `node+0x88/+0x90`必须匹配额外取得的wrapper，各自`495094/4950ac`包及RAW包首指针blob必须有效。非空fileloader不是缓存有效证明；旧IIQ文件loader没有独立所有权支持，不能承诺历史批量8K导出。
- 当前形状准入要求源图长边大于 7680。较小输入不会放大；IQ4 150MP 的 Sensor+ 图像长边约 7102，因此该输入不进入本候选的 8K 渲染。选择 4K 可使用原有路径。其他传感器/RAW 格式是否兼容需按真实输入验证。
- 4K 选择保留原有原厂 JPEG 渲染和保存路径。原厂 JPEG 属性继续使用 native enum 1；扩展 choice 1 并不传成原厂未知 enum 2。
- 8K 输入、缓冲或渲染失败时，不输出小尺寸文件冒充 8K。失败不能授权删除 RAW；普通 JPEG Only 收据仍要求所有必需卡的 JPEG 已成功关闭并发布。
- Black Ref、校准及未知照片身份不进入普通 8K/叠加准入或 JPEG Only 删除。此声明是代码边界，传感器动态范围和真实黑参考工作仍需设备验收。
- 两张叠加生成的 `DExxxxxx.JPG` **仍为 4K**。普通 JPEG 可为 8K；合成单独使用缩小的 RGB 副本，原片按保存格式保留。4K 与 8K 切换不应混合一轮中不同尺寸的输入，相关配对取消契约应单独审查。
- 这里没有新增 Capture One 的 JPEG 下载/通知或无卡联机输出。既有 XQD/SD 保存策略继续决定写卡目标，不能把写卡成功视为主机接收成功。

## 配置与相机文案

尺寸写入独立 UBIFS 记录 `/mnt/qspi/iq4-jpeg8k80.cfg`，备份为同名 `.bak`。记录验证、原子替换及同步采用已有检查模式；陌生记录、符号链接或身份不符时拒绝覆盖。首次缺少记录或读取失败时使用 4K。保存返回成功后，运行期才更新选择、策略代次和容量显示；rename 成功而目录同步失败时返回失败，重试同一选择仍须证明同步成功。

| English | 中文模式 | 含义 |
| --- | --- | --- |
| JPEG Size → 4K / 8K | JPEG尺寸 → 4K / 8K | 仅提供真实尺寸选项。 |
| JPEG Quality | JPEG质量 | 当前编码质量 100。 |
| JPEG Status / Ready | JPEG状态 / 就绪 | 工作状态，不是上一张 8K 已验收的证明。 |
| 8K interface mismatch | 8K接口不匹配 | 原厂接口或绑定不符合当前版本。 |
| 8K source size unsupported | 8K原始尺寸不支持 | 真实源尺寸不满足 8K 准入，不放大较小输入。 |
| 8K RAW cache unavailable | 8K原始缓存不可用 | 当前照片没有可安全持有的完整 RAW 缓存。 |
| 8K orientation unsupported | 8K方向不支持 | 当前方向值不在已核对范围。 |
| 8K source metadata mismatch | 8K原始信息不匹配 | 初始化 reader 的完整尺寸、裁切或有效尺寸不匹配。 |
| 8K render request mismatch | 8K渲染请求不匹配 | 源对象、目标对象或 ROI 请求不属于本次任务。 |
| 8K file source unsupported | 8K文件来源未接通 | 历史 IIQ 文件 loader 不在已支持的缓存路径内。 |
| 8K photo identity mismatch | 8K照片身份不匹配 | 照片节点或编号与本次任务不一致。 |
| 8K source unsupported | 8K原始图像不支持 | 未知或旧 detail 的保守回退，不显示调试编号。 |
| 8K buffer unavailable | 8K工作内存不足 | 独立资源无法安全取得。 |
| 8K render failed | 8K渲染失败 | 原厂渲染或最终覆盖/结果检查失败。 |

选项勾选由实际 getter 决定。忙碌、绑定失败或配置保存失败时 setter 拒绝选择，不显示假勾选，也不发布新的内存状态。

## 验证入口与验收层级

正式主机入口是 `python3 tests/run_current.py`，用 [测试清单](../../../tests/current_host_cases.json) 核对本版实际运行的用例，而不是从目录中的测试文件推断已经通过。

开发与默认两次完整源码构建各重编译170对象、连接82 hooks，7项构建检查全部通过，每个对象、User和FWP完全一致，`exact_release_reproduced=true`。8K的12连接点、108窗口/14,320字节、29请求语义、35来源语义及114资源检查全部通过；23组正式主机回归与57项工具测试通过，见[7.0.6验证目录](../../../docs/verification_7.0.6/README.md)。新来源fixture隔离PASS；旧7.0.5提交95c877c在同一BOTH成功断言确定性SIGABRT。两全新输出目录位于同一macOS arm64源码根，不是独立克隆，也不运行相机。

历史7.0.4开发/默认构建的170对象、82 hooks、23主机组及57工具测试通过，8K检查为12连接点/71窗口9944字节/114资源指令；[冻结记录](../../../docs/verification_7.0.4/README.md)保持旧版本含义。随后用户实机的请求不匹配反馈表明，这些主机结果没有证明其实际8K渲染链正确。

| 检查 | 能证明的事项 | 不能证明的事项 |
| --- | --- | --- |
| 原件静态资源与接口分析 | 指定原件的容量、调用点、请求/引用布局。 | 当前候选在设备上的图像和时序正确。 |
| [test_size_settings.c](test_size_settings.c)、[test_menu.c](test_menu.c) | 配置重读/失败注入、菜单勾选与双语文案。 | 真实 UBIFS 冷启动和相机触摸行为。 |
| 容量、收据、worker、DE downsample 主机用例 | 策略冻结、失败保 RAW、退休 pending、尺寸分桶和独立缩小副本。 | 原厂 RAW 渲染的颜色、接缝、内存峰值和耗时。 |
| [真实 JPEG 解码收据](../../../analysis/firmware/jpeg_7680_80/ui_host/REPLAY_DECODE_HOST.json) | 生成的 7680 JPEG 经实际生产 file/probe/entropy decoder 处理，含方向与 LCD fit/crop。 | 从 RAW 成功生成 8K，或机内图库/重启回放成功。 |
| 精确版本相机验收 | 需另存包哈希、操作、文件尺寸与结果。 | 当前没有这项验收记录。 |

设备阶段须检查真实 RAW 格式、横竖向与旋转、四块边界/色调/镜头校正、连续拍摄、卡失败、原片保留、回放与放大、冷启动、正常关机，以及切回 4K 后的回归。内存预算或主机填色替身不能代替这些检查。

## 禁用与恢复

等待当前 JPEG 保存结束，在 Storage Setup → JPEG Size（存储设置 → JPEG尺寸）选择 **4K**，确认实际勾选已变化。要关闭扩展 JPEG 保存，使用既有 IIQ Only（仅IIQ）输出策略。不要删除配置文件作为普通用户操作。

需要回装时，使用已经保存的**准确旧版本**及其校验和；未加入 8K 的冻结基线为 **IQ4 7.0.2 / P1Linux 7.00.2 / IQ 7.00.2 / System 9.00.2**，FWP SHA-256 为 `76aed35ec5b261d4360f318455de4a219f3b8bda0eb84c75800e771cf1009d75`，步骤见 [7.0.2 安装与恢复](../../../deploy/iq4_7.0.2/README.md)。新版尺寸配置独立于旧版设置，旧版不读取该记录。

只在相机仍能正常启动时，上述原厂菜单回装路线才适用。它不证明应用无法启动时的独立恢复；对应原件备份和恢复边界仍应遵守 [AGENTS.md](../../../AGENTS.md)。
