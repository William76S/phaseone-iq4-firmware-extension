# IQ4 项目交接

新开发者从[接入指南](docs/AGENT_START_HERE.md)与[AGENTS](AGENTS.md)开始，用 `python3 tools/repro/navigate.py --feature jpeg` 查当前生产源、连接点和正式测试。仓库是自行编写扩展加精确原厂二进制，不含原厂完整源码；目录编号是研究阶段，不代表固件版本。

## 当前候选

**7.0.10 · 2026-10-12**，P1Linux/IQ7.00.10，System9.00.10。当前普通JPEG尺寸仅0=4K、2=24MP；8K退出菜单、保存路由及容量策略。开发与默认两次完整源码构建各170对象/88 hooks，7项检查通过，逐对象/User/FWP一致；25正式主机组、57工具测试通过。精确hash见[release.json](tools/repro/release.json)、[安装说明](deploy/iq4_7.0.10/README.md)及[验证](docs/verification_7.0.10/README.md)。两全新输出来自同一macOS源码根，不是独立克隆或Linux验证。agent本轮只离线开发，未连接相机；本版提速及完整设备验收尚未完成。

7.0.9交付后用户已报告24MP能跑：总计9781ms、渲染6467、解码934、缓存216、RAW处理3843、拼接1058、编码2091、写卡156。[原读数](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)按当时计时页顺序映射，块数、设备精确身份和原图未确认。不能把该旧反馈当作7.0.10的速度、文件或持久验收。

## 24MP处理和本次优化

- mode2从完整RAW请求≤0.5的原厂small-scale图。14204×10652→fp32 0.39847931265830994→5660×4245。一次ROI；长边≥11320才准入，Sensor+拒绝；历史IIQ重新加载未接通。
- 原厂public矩形按6*int(1/scale)-1扩边11，再由原厂矩阵得完整active ROI。consumer完成回写 int(fp32(output/scale)) =14204×10653，与原始10652不同；dequeue和completion分别严格匹配。失败/OOM也可能回写0，精确TID/代次/result property仍拦截到完整consumer结束。
- decoded容量由初始化reader六getter计算，正常Settings+30=0，不新增input-sized fmt13。准入采用 decoded+(outputW+128)*(outputH+128)*20+64MiB；graph border/真实峰值未知，原OOMhook与view实际范围判定保留。
- 复用准确持有的RAW/mono wrapper、包、blob/长度；私有请求清fileloader，producer独立loader仍正常close/unlock。源引用和独立RGB/mono资源保留到完整consumer结束，包括timeout/late。
- 24MP有界NEON RGBA→RGB仅复制每个像素的字节1/2/3，跳过字节0；mono改为有界逐行复制。输入extent、stride、有效区域、输出范围及不重叠检查在写入前完成，尾部不越界。原厂4K像素packer不使用这条优化。
- 24MP无旋转结果在完整consumer fence后交换独立RGB描述符/像素所有权，省去最后一次RGB复制；旋转结果继续有界转换，不进入交换捷径。RAW解码、校准、Black Ref、native processing及质量100不变。
- 原厂有界100MiB编码，worker验证24MP实际长边5660。所有必需JPEG关闭发布后才允许JPEG Only删除本次普通RAW；失败保RAW。XQD/SD路由及Black Ref分类保持。
- 普通24MP另用独立缩小到4K的RGB副本供两张叠加；DE保存固定4K。一轮两张之间不切尺寸。容量仅4K/24MP两桶，错误状态冻结任务mode。

[小倍率原件证据](analysis/firmware/jpeg_24_native_81/README.md)、[当前模块](tools/firmware/jpeg_8k_80/README.md)和[资源生命周期](docs/RESOURCE_LIFECYCLES.md)说明不同边界；本版[JPEG原厂检查](docs/verification_7.0.10/NATIVE_JPEG_CHECKS.json)为18连接点/131窗口/16732字节，[packing检查](docs/verification_7.0.10/NATIVE_PACKING_CHECKS.json)69项，[链接确认](docs/verification_7.0.10/PACKING_LINKED.json)记录两处调用及实际NEON；[资源](docs/verification_7.0.10/RESOURCE_CHECKS.json)114项通过。正式测试与源码闭包查本版冻结证据。主机替身未执行原厂RAW processor。

## 配置与4K测量

v1魔数、版本和20字节布局不变。完整校验的旧choice1只读加载为0，不在启动时重写；后续成功setter才以现有原子保存/备份流程写0或2。缺失/读取失败默认4K，陌生记录不覆盖，保存失败不假勾选；扩展尺寸不写成未知原厂enum，native JPEG enum继续1。

JPEG耗时现在13行，新增RGB/mono打包，最近普通4K或24MP结果冻结来源，切菜单不改名，重启清空。4K只观察准确的新拍普通收据和匹配原厂job：请求身份、producer/consumer、完成边界只读跟踪。foreign/replay/不匹配任务不借入测量，不改变4K请求、原厂packer或像素结果。渲染包含解码/缓存/处理/打包，父子耗时不能相加；4K未独立测得的packing不得据零值推断无需打包。

## 下一步设备验收

另有[手动色温／色调白平衡接入研究](docs/features/manual-white-balance.md)。已定位原厂转换和自定义槽后端，尚未接入生产或打包；继续研究需确认原厂 setter、范围、持久化和通知，不直接把通用 RGB 公式写入 C1/C2/C3。7.0.10 不含该新功能。

用IIQ16EX、IIQ+JPEG、2400万像素、关闭DE合成保存，新拍一张，实际读卡检查5660×4245及完整图像，读取JPEG状态与13行耗时。重复同条件测量第一张及后续照片，比较7.0.9时先核对条件和实际文件；不能预先承诺提速。失败时保留完整友好状态与RAW，不盲目重试。

还需4K切回与准确新拍计时、四旋转、连续保存、JPEG Only成功/失败保RAW、双卡满卡/移除、回放/重启、Black Ref及正常关机。旧8K配置只读迁移和后续成功保存备份需相机UBIFS验证，主机fixture不替代。

若发生真实原厂OOM，先保存状态与cleanup证据，确认上次请求完整结束，再研究受限替代请求。不能隐藏实际分配失败、抬容量常量或小图冒充成功。

## 历史结果

7.0.6原始8K文件能严格解码，但79.86%黑区，像素地址与旧1600×1200缓存相符。原厂void内存失败/外层成功机制有静态证据，设备该次OOM未捕获。7.0.7改16块和精确OOM保护，用户报告画面正确。7.0.8用户抄录总计43936ms、RAW处理25992ms、16块，设备hash/新文件未独立取得。[原读数](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)

历史8K实现保存在Git历史，旧版冻结验证不改写；它不属于7.0.10普通JPEG生产入口。不同输出尺寸不能作为同尺寸提速比较。早期50%/Sensor+/24MP实验仍撤回，7.0.9重新接通的小倍率路径有独立证据，本次只优化其像素搬运。

## 开发与设备边界

按[发布流程](docs/RELEASE_WORKFLOW.md)做完整开发构建→冻结→默认复建→证据归集，不使用旧对象掩盖源缺失，不覆盖历史验收。原厂SHA、原字节、ABI、校准、RAW与Black Ref要求继续生效。正式主机清单是 tests/current_host_cases.json，目录内额外测试不自动算执行。

本包只替换IQ4 User；XF界面/所有实体快门、Capture One JPEG双文件链、LUT、硬件视频编码、1080p60、视频回放未完成。录像764p/480p H.264 MP4保留。实际JPEG与DE回放/卡失败/关机组合待本版验收；XQD慢Ready原因未知。

相机连接/控制/部署只由唯一执行者串行。对应原件和恢复不明的写入暂停，继续离线工作；正常启动回装不是User不启动时独立恢复证明。无校准/密钥/安全记录授权。Lock Basic原因未查实，用户冷启动保存设置已恢复，不归责用户、不宣称调试绝对无因果，不重新做PIN试验。

公开仓库不含原厂组件、SDK、设备备份、私人照片与绝对个人路径。保留第三方许可。[研究取舍](docs/RESEARCH_HISTORY.md)与[资源生命周期](docs/RESOURCE_LIFECYCLES.md)支持没有聊天历史的agent继续开发。
