# IQ4 项目交接

新开发者从[接入指南](docs/AGENT_START_HERE.md)与[AGENTS](AGENTS.md)开始，用 `python3 tools/repro/navigate.py --feature jpeg` 查当前生产源、连接点和正式测试。仓库是自行编写扩展加精确原厂二进制，不含原厂完整源码；目录编号是研究阶段，不代表固件版本。

## 当前交付

**7.0.9 · 2026-10-12**，P1Linux/IQ7.00.9，System9.00.9。新增约24MP原厂小倍率JPEG候选，保留4K和8K。170对象/86hooks的开发与默认完整构建逐对象/User/FWP相同，23主机组和57工具测试通过。精确hash见[release.json](tools/repro/release.json)、[安装说明](deploy/iq4_7.0.9/README.md)与[验证](docs/verification_7.0.9/README.md)。agent未连相机、未推GitHub；用户已报告24MP能跑及9781ms总计。[原读数](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)按计时页顺序映射，块数/设备精确身份/原图未确认，完整持久验收仍待完成。

## 新24MP分支

- 枚举0=4K、1=8K、2=24MP；尺寸独立cfg v1布局不变，兼容旧0/1，新2持久保存。当前native JPEG enum继续1，扩展尺寸不传成未知原厂enum。
- mode2从完整RAW请求≤0.5的原厂small-scale图。14204×10652→fp32 0.39847931265830994→5660×4245。一次ROI，不分16块，不生成8K后缩小；长边≥11320才准入，Sensor+拒绝。
- 原厂public矩形按6*int(1/scale)-1扩边11，再由原厂矩阵得完整active ROI。consumer完成回写 int(fp32(output/scale)) =14204×10653，与原始10652不同；dequeue和completion分别严格匹配。失败/OOM也可能回写0，精确TID/代次/result property仍拦截到完整consumer结束，不能delegate提前唤醒。
- 从初始化reader六getter计算decoded区，正常Settings+30=0无可选input-sized fmt13。准入采用 decoded+(outputW+128)*(outputH+128)*20+64MiB，与旧8K RAW-ROI32B公式分开；它是保守估算，graph border/真实峰值未知，原OOMhook和view实际范围最终判定保留。
- 复用现存且准确持有的RAW/mono wrapper、包、blob/长度；私有请求清fileloader，producer独立loader仍正常close/unlock。文件单来源/历史IIQ不支持。源引用、三组独立RGB/mono资源持有到consumer结束，包括timeout/late；原厂像素算法/参数没有修改。
- 原厂有界100MiB编码，worker验证24MP实际长边5660。所有必需JPEG关闭发布后才允许JPEG Only删除本次普通RAW；失败保RAW。XQD/SD路由和Black Ref分类保持。
- 普通24MP另独立缩到4K供两张叠加，DE保存固定4K；8K旧half平均仍原样。三种尺寸容量分别观测。菜单JPEG耗时新增冻结来源尺寸，错误状态也冻结任务尺寸，改当前选择不会重命名旧错误。

[小倍率原件证据](analysis/firmware/jpeg_24_native_81/README.md)有61精确指令、15窗口/1704B与可重跑checker。[模块](tools/firmware/jpeg_8k_80/README.md)、[当前原生接口检查](docs/verification_7.0.9/NATIVE_24MP_CHECKS.json)、[源码闭包](docs/verification_7.0.9/SOURCE_LOCK.json)与正式host报告分别证明不同层级；替身未执行native RAW processor。

## 实机反馈与下一步验收

用户报告总计9781ms、渲染6467、解码934、缓存216、RAW处理3843、拼接1058、JPEG编码2091、写卡156。渲染内未分项1474ms，顶层残差9ms；父子耗时不相加。不同尺寸的24MP与旧8K不能作为同尺寸纯提速比较。

用IIQ16EX、IIQ+JPEG、2400万像素、关闭DE合成保存，新拍一张；读实际JPEG尺寸/完整图像和JPEG状态，JPEG耗时来源应24MP、成功1块，记录总计/渲染/RAW处理/编码/写卡及关机。失败时读完整友好状态，不重复盲试。4K切回、8K保持、四旋转、连续保存、JPEG Only成功/失败保RAW、双卡、回放/重启、Black Ref需要回归。

若实际原厂OOM，先保存当前状态与cleanup证据，确认上一个请求结束，再考虑分别受限的低倍率2×2请求；必须处理全局scaled origin与边界取整接缝，不能直接拼四个ceil尺寸。不能把实际分配失败隐藏为成功、把fallback16全倍率当新small-scale、或只抬容量常量。

## 历史结果与其含义

7.0.6原始8K文件能严格解码，但79.86%黑区，像素地址与旧1600×1200缓存相符。原厂void内存失败/外层成功解释已证，设备该次OOM未捕获。7.0.7改16块和精确OOM保护，用户报告画面正确。7.0.8用户抄录总计43936ms、RAW处理25992ms、16块，设备hash/新文件未独立取得。[原读数](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)

8K保留完整倍率16个偶数ROI与全局取样。native decoder按缺失行缓存工作，调用次数不代表整张解压次数；渲染父项含内层耗时，不能直接相加。新24MP将处理输出缩小并减少请求次数，用户本次报告总计9.781秒；继续优化应先查RAW处理3.843秒与渲染内未分项1.474秒，其次编码2.091秒。早期50%/Sensor+/24MP实验仍撤回，本版重新接通的小倍率实现独立验证，不复用旧成功结论。

## 开发与设备边界

按[发布流程](docs/RELEASE_WORKFLOW.md)做新版本完整开发构建→冻结→默认复建→证据归集，不使用旧对象掩盖源缺失，不覆盖历史验收记录。原厂SHA、原字节、ABI、校准、RAW与Black Ref要求继续生效。正式主机清单是 tests/current_host_cases.json，额外目录内测试不自动算执行。

本包只替换IQ4 User；XF界面/所有实体快门、Capture One JPEG双文件链、LUT、硬件视频编码、1080p60、视频回放未完成。录像764p/480p H.264 MP4保留。实际JPEG与DE重启回放/卡失败/关机组合待本版验收；XQD慢Ready原因未知。

所有相机连接/控制/部署只由唯一执行者串行。对应原件和恢复不明的写入暂停，继续独立离线工作；正常启动回装不是User不启动时独立恢复证明。无校准/密钥/安全记录授权。Lock Basic原因未查实，用户冷启动保存设置已恢复，不归责用户、不宣称调试绝对无因果，不重新做PIN试验。

公开仓库不含原厂组件、SDK、设备备份、私人照片与绝对个人路径。保留第三方许可。源码导航、[研究取舍](docs/RESEARCH_HISTORY.md)与[资源生命周期](docs/RESOURCE_LIFECYCLES.md)支持没有聊天历史的agent继续开发。
