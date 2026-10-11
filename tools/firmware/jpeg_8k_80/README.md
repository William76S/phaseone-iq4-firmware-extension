# 普通JPEG：4K与24MP原厂低倍率路径

本模块的当前生产入口仅提供 **4K和24MP**。4K保持既有原厂渲染、像素打包与保存；24MP用一次完整RAW ROI接原厂≤0.5小倍率处理，再交给原厂JPEG编码与卡发布。`jpeg_8k_80`是历史源码目录名，不表示8K仍可选择。

**当前开发候选7.0.10（2026-10-12）**，P1Linux/IQ **7.00.10**、System **9.00.10**。两次完整源码构建各170对象/88 hooks、7检查通过，逐对象/User/FWP一致；25正式主机组与57工具测试通过，精确结果及hash查[release.json](../../repro/release.json)和本版生成证据。本轮agent未连接相机，7.0.10没有实机速度或完整持久验收。原厂应用是精确绑定的二进制输入，本仓库不含其完整源码。

7.0.9交付后用户报告24MP能跑：总计9781ms、渲染6467、解码934、缓存216、RAW处理3843、拼接1058、编码2091、写卡156。[原读数](../../../docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)按当时页面顺序映射，块数、设备hash和原图未独立确认；这是旧版反馈，不是本版提速证据。

## 当前尺寸与配置

JPEG Size菜单为 **4K / 24MP（2400万像素）**，扩展choice只接受0/2，native JPEG enum继续1。旧v1魔数、版本、20字节布局保留；完整校验的旧choice1（8K）在加载时只读归一为0（4K），不改写磁盘原记录。后续成功保存0/2时才按原子写入与备份流程更新。

配置为 `/mnt/qspi/iq4-jpeg8k80.cfg`，备份同名 `.bak`。缺记录/读取失败默认4K，陌生记录、符号链接或身份不符拒绝覆盖。实际setter成功后才更新内存选择、策略代次及容量；rename成功而目录同步失败仍返回失败，重试必须证明同步完成。真实UBIFS冷启动、迁移及故障恢复仍需设备验证。

8K不进入当前普通JPEG菜单、worker尺寸路由或容量观测；历史实现、研究目录和冻结证据保留。旧版回装前宜先成功保存4K，避免旧模块把choice2视为陌生记录；不要删除配置规避校验。

## 24MP请求、输入与完成

151MP的14204×10652输入目标 **5660×4245（约24.03MP）**，竖拍按orientation交换宽高。原厂fp32倍率 **0.39847931265830994**，尺寸按原厂向上取整生成。源长边≥11320才能保证倍率≤0.5；约7102长边的150MP Sensor+拒绝且保RAW，不修改RAW格式或放大较小来源。历史IIQ文件loader和批量All大图导出未接通。

来源必须是普通新拍、可精确持有的完整RAW/mono缓存：`node+0x88/+0x90`匹配额外租用的wrapper，`495094/4950ac`包独立有效，RAW包blob和字节数有效。原producer请求可同时有loader和cache；只将准确私有请求的`+0x38`清零，原请求与producer loader正常close/unlock保留。源引用及RGB/mono资源持续到完整consumer结束，包括timeout/late。

原厂public矩形按6*int(1/scale)-1扩边11，再由原厂矩阵得到active ROI。consumer完成反算14204×10653，与提交的14204×10652不同，提交和完成分别严格校验。失败/OOM可能回写0；精确TID/代次/result property继续拦截到完整consumer退出，不能提前delegate通知。超时不等于worker已停止。

decoded容量由初始化reader六getter计算；Settings+30保持0，不新增可选input-sized fmt13。24MP预检 decoded+(outputW+128)*(outputH+128)*20+64MiB 是保守准入，非实测峰值；graph border未知，原厂OOM检测和实际view边界判定保留。[原件小倍率证据](../../../analysis/firmware/jpeg_24_native_81/README.md)与[资源生命周期](../../../docs/RESOURCE_LIFECYCLES.md)说明请求、buffer和失败边界。

## 7.0.10的24MP像素搬运优化

| 操作 | 当前行为与边界 |
| --- | --- |
| RGBA→RGB | 仅mode2采用有界NEON，每四字节像素跳过byte0，复制byte1/2/3；16像素块加有界标量尾部。 |
| mono | 验证真实region、stride及extent后按行复制有效像素，不读行padding。 |
| 无旋转最终图 | 完整consumer fence后交换独立RGB描述符/像素所有权，省去最后RGB复制。 |
| 旋转最终图 | 不进入交换捷径，继续有界方向转换与复制。 |

打包在写入前验证宽高、输入extent、stride、目标容量及不重叠；输入指针是已验证的view region，不是未经偏移的分配基址。NEON与标量遵循原厂`7b982c`的字节1/2/3约定，不假定byte0是RGB中的R。资源只有精确消费者完整退出后才可交换或归还，不能为省复制提前释放。

这些优化只接24MP。原厂4K像素packer、RAW解码/行缓存、校准、Black Ref、native processing、压缩参数和JPEG质量100保持原实现。主机字节等价与边界验证不证明真实图像或提速；需同条件实机比较。

## 编码、卡保存与叠加

24MP使用原厂100MiB有界目标区；满缓冲走已核对的原厂setjmp/longjmp错误路线，返回失败，不增长到外层无法取得的新指针、不发布部分JPEG。worker要求实际长边5660；渲染失败不以4K冒充24MP。

XQD/SD输出、归档与溢出策略决定卡目标。JPEG Only必须等所有必需JPEG成功关闭并发布，才删除准确属于本次普通拍摄的临时RAW；失败、Black Ref、校准与未知身份不授权删除。Capture One的JPEG下载/通知和无卡联机输出未接通。

`DExxxxxx.JPG`两张叠加合成固定4K。普通24MP保留独立RGB，另缩小副本供叠加；不修改普通图或RAW，一轮两张之间不切尺寸。容量只按4K/24MP分别观测，DE仍单独保守预留。

## 4K/24MP耗时

**Storage Setup → JPEG Size → JPEG Timing（存储设置→JPEG尺寸→JPEG耗时）**有13行：总计、渲染请求、RAW解码、RAW缓存、RAW处理、RGB/mono打包、拼接、JPEG编码、写卡、块数、渲染包含、JPEG尺寸、状态。最近普通4K或24MP任务冻结来源，切菜单不改名，RAM记录重启清空；失败状态也绑定任务mode。

24MP新增打包子项，包含在render内。无旋转交换可减少assembly，但没有实机提速结论。4K通过准确的新拍普通收据与原厂job绑定只读跟踪，foreign/replay/不匹配任务排除；不替换原厂4Kpacker，不改变请求、完成结果或缓冲。4K未独立观测的打包不能由零值推断不存在。

总计不含曝光/初始RAW拍摄；渲染已含解码、缓存、处理和打包，不能相加。调用次数不代表整张RAW解压次数；写卡含同步、关闭、发布及必需多卡累计。测量基准关闭DE合成并读卡核实图像。[完整测量指南](../../../docs/JPEG_8K_TIMING.md)

## 接入与验证

| 文件 | 职责 |
| --- | --- |
| [render.h](render.h)、[render.cpp](render.cpp) | mode2小倍率请求、输入租约、结果、完成fence、有界编码；mode0原厂任务只读计时。 |
| [geometry.h](geometry.h) | 24MP fp32倍率与原厂ceil尺寸。 |
| [pack.h](../jpeg_24_opt_82/pack.h) | 24MP有界RGBA→RGB、mono逐行复制。 |
| [size_settings.h](size_settings.h)、[size_settings.c](size_settings.c) | v1读取、旧choice1只读归一、choice0/2原子保存及备份。 |
| [JPEG菜单](../localization_70/jpeg_menu.c)、[语言目录](../localization_70/catalog.def) | 4K/24MP实际勾选、13行耗时与冻结错误来源。 |
| [存储运行期](../capture_capacity_70/storage_runtime.cpp) | 每张照片尺寸策略、原厂job/24MP请求、编码发布和4K计时绑定。 |
| [RAW收据](../jpeg_only_retire_75/receipt.cpp) | 准确普通拍摄身份与成功发布后JPEG Only清理。 |
| [容量估算](../capture_capacity_70/runtime.cpp) | 两个有效尺寸的JPEG观测和保守预留。 |
| [downsample.h](downsample.h)、[downsample.c](downsample.c) | 24MP独立缩到4K供两张叠加。 |

原厂绑定 **P1Linux6.03.21**，User SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。地址、布局与ABI不可用于其他版本、XF或其他相机。接线按[新增功能](../../../docs/ADDING_A_FEATURE.md)登记pins、recipes、连接与测试，并按[发布流程](../../../docs/RELEASE_WORKFLOW.md)冻结本版产物。

正式主机入口 `python3 tests/run_current.py`；当前25组清单覆盖当前生产入口，包括24MPpacking字节/边界、原厂4K任务计时匹配、配置归一及后续保存、旋转、完成/timeout、失败保RAW。主机替身不执行原厂像素算法，不运行相机UBIFS/菜单或证明设备内存峰值。原厂JPEG静态检查18连接点/131窗口/16732字节、低倍率61指令、packing69项和资源114项通过；[链接报告](../../../docs/verification_7.0.10/PACKING_LINKED.json)确认两处实际packing调用及NEON，三计时桥ABI见[报告](../../../docs/verification_7.0.10/PROFILE_ABI.json)。本版构建成功与设备验收分别记录。

## 历史证据

7.0.6保存的7680×5760主JPEG约79.86%为黑；[像素损坏](../../../analysis/firmware/jpeg_7680_80/PIXEL_CORRUPTION.md)与[工作区失败](../../../analysis/firmware/jpeg_7680_80/WORKSPACE_FAILURE.md)有静态证据，该次设备OOM未取得。7.0.7改4×4共16块、每扩边像素32字节保守预检和精确OOM日志检测，用户后来报告图像正确但较慢。7.0.8抄录总计43936ms/16块，[历史读数](../../../docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)未独立绑定新原图及设备hash。历史版本的主机/构建结果和冻结目录保持其原含义，不属于7.0.10验收。

7.0.4区分RAW包与decoded view，7.0.5修正photo ID与catalog index、原厂W−1/H−1矩形及Request X/Y→Settings Y/X，7.0.6修正准确缓存与loader并存的私有来源选择。相关旧研究继续保留，不能从旧目录名自动开启退役8K保存路径。

## 使用、禁用与恢复

初次24MP验收使用IIQ16EX、IIQ+JPEG、2400万像素、质量100、关闭保存合成，检查实际5660×4245、完整色调/镜头校正、四方向、连续保存、耗时、卡失败、RAW保留、回放/重启、Black Ref与关机。4K切回后另新拍并检查冻结计时来源。

等待保存结束，选择4K并确认勾选可回到原厂4K渲染；仅IIQ可关闭JPEG保存，不删除配置。精确旧版本正常启动回装见[7.0.2安装与恢复](../../../deploy/iq4_7.0.2/README.md)。这不证明User无法启动时的独立恢复；设备备份与恢复边界遵守[AGENTS](../../../AGENTS.md)。
