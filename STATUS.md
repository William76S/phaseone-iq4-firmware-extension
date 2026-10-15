# 当前状态

**2026-10-15 · 7.1.10 退出LV自动恢复待命测试版，实机待验证。** 选择Always On后进入Live View会暂时暂停机械同步待命，菜单继续保留该选择，状态显示“实时取景中暂停”；退出LV后，等待原厂拍摄清理、LV完全结束和准备条件满足，再自动准备一次，不必重新选菜单。LV期间原厂触屏／XT快门及录像操作不被待命输入守卫拦截。

[IQ4_7.1.10.fwp](deploy/iq4_7.1.10/IQ4_7.1.10.fwp)：P1Linux/IQ **7.01.10**、System **9.01.10**，日期 **2026-10-15**；SHA `ecaea27e47521442655aa697938da099a6366baab4405e3be7554c20b79e147b`。190对象双完整源码构建逐对象／User／FWP一致；140 hooks、1439原件窗口、51组正式主机及61工具检查通过。 本轮未连接相机；LV进出、退出后第一次机械触发及原厂清理仍待实机确认。[使用与试测](docs/RELEASE_7.1.10.md) · [本版验证](docs/verification_7.1.10/README.md)

仅经类型与身份检查的原厂LV请求／活动状态创建可恢复暂停。同步等待前的旧待命请求通过原厂取消及真实Done／空闲退出；真实匹配DoneFlushing收据优先，已进入拍摄的照片继续RAW／Black Ref及读出。退出LV必须八项现有LV状态均明确关闭、旧事务和body退出、原厂事件队列出现空闲机会，再核全套环境及Ready；原厂LV历史字节不清零。Original／Off、主动中止、关机、热保护和非LV错误取消恢复。内部暂停状态与输入是否拦截分开，恢复以原子切换和新代次避免重复请求或覆盖Off。保留7.1.9显示修复及已有功能；没有实现LV更新与外部机械曝光同时运行。入口`low_latency_preparation_96/runtime.cpp`、`f4_shutter_control_64/shutter.cpp`，依据见`analysis/firmware/standby_lv_resume_103/REVIEW.md`。

## 7.1.9交付时记录

**2026-10-15 · 7.1.9 待命快门秒数显示修复候选，实机待验证。** 用户在7.1.8实测Always On仍显示不断变化的秒数及快门图标。本版把秒数隐藏范围绑定到扩展实际持有的普通拍摄主体，覆盖原厂DoneFlushing等待收据返回后、普通拍摄主体结束前仍持续的CaptureExposing状态；静态快门图标保留。长曝光、Black Ref、延迟拍摄及Original显示仍走原厂路径。该改动仅涉及显示，不修改曝光、传感器准备或采集计时。

[IQ4_7.1.9.fwp](deploy/iq4_7.1.9/IQ4_7.1.9.fwp)：P1Linux/IQ **7.01.9**、System **9.01.9**，日期 **2026-10-15**；SHA `cc4632fbf9d09072ad17f3a4b12cf89a77b308408eebe37b46fa74d950f17d99`。190对象双完整源码构建逐对象/User/FWP一致；140 hooks、1439原件窗口、51组正式主机及61工具检查通过。本轮未连接相机；快门显示、重复机械触发、切回Original及正常关机仍待本版实机确认。[使用与试测](docs/RELEASE_7.1.9.md) · [本版验证](docs/verification_7.1.9/README.md)

原厂构造与计时指令模拟证实旧7.1.8适配器在等待条件为真时能隐藏文本，不能据此确定现场持续显示的唯一原因。原厂DoneFlushing不会立即结束CaptureExposing显示；新谓词`iq4_standby_display_body_102()`保持严格的owner／代次／普通stage1或6作用域，在该主体退出、Off或维护取消后恢复原厂显示。新范围也隐藏这一状态的初段实际曝光秒数，但后续LongExposing仍显示。原始采集等待谓词和取消协议保持。保留7.1.8竖拍透视、7.1.7卡维护及其他既有功能。源码入口为`low_latency_preparation_96/runtime.cpp`、`timer_ui.cpp`；原件证据在`analysis/firmware/standby_animation_102/`。

## 7.1.8交付时记录

**2026-10-15 · 7.1.8 透视校正竖拍修复候选，实机待验证。** 旧JPEG及LV透视实现限定横向。现在按本张冻结的0／90／180／270度方向处理4K／24MP；90／270交换传感器长短边，原厂已经旋转的RGB不再转，光轴俯仰不交换／反号。LV辅助框逆映射到后背传感器坐标，Ratio Mask优先，仍只校正俯仰。

[IQ4_7.1.8.fwp](deploy/iq4_7.1.8/IQ4_7.1.8.fwp)：P1Linux/IQ **7.01.8**、System **9.01.8**，日期 **2026-10-15**；SHA `734ea2bc0bb3563b4efae572b21abf3ea546d2b079399e2cc8701fa2476fa3b6`。190对象双完整源码构建逐对象/User/FWP一致；140 hooks、1439原件窗口、51组正式主机及61工具检查通过。JPEG worker86场景、收据103组，另有原厂23指令／12拍摄角度及12边界方向病例。未连接相机，实机JPEG方向、保存、正常关机及原问题完整因果仍待确认。[使用与试测](docs/RELEASE_7.1.8.md) · [本版验证](docs/verification_7.1.8/README.md)

失败退场补齐编码后原厂7的语义：精确资源退出且本张pending清理成功才返回终止失败5；失败保RAW，未知占用不强清；编码前回放繁忙仍重试。卡与联机共用冻结方向并核当前节点身份。保留7.1.7卡维护及其他既有功能；RAW／Black Ref、原厂像素处理、录像、DE合成图不改变。当前150MP／零移轴／±35度域仍保留，Sensor+不纳入本次校正。下一步由用户刷卡验证两侧竖拍、4K／24MP与两输出格式后正常关机。入口 `perspective_90/orientation.h`、`geometry.h`、`runtime.inc`、`jpeg_only_retire_75/receipt.cpp`、`capture_capacity_70/storage_runtime.cpp`、`tether_jpeg_97/router.cpp`。

## 7.1.7交付时记录

**2026-10-15 · 7.1.7 卡格式化兼容性修复候选，实机待验证。** 已补齐新增图库在原厂卡维护状态下继续申请访问的缺口，以及最终空闲检查与新 JPEG 任务之间的竞态。Original／Always On 都自动暂停相关扩展，待命通过真实取消／完成记录清理，待存照片先完成；再调用原厂格式化。取消或完成后恢复访问，保留用户选择，SD同样接入。

[IQ4_7.1.7.fwp](deploy/iq4_7.1.7/IQ4_7.1.7.fwp)：P1Linux/IQ **7.01.7**、System **9.01.7**，日期 **2026-10-15**；SHA `815d44def1a2baaefbb8c60c464e6f0c287592aa66f645b62f4e16bc4f3a93de`。190对象双完整源码构建逐对象/User/FWP一致；140 hooks、1427原件窗口、51组正式主机和61工具检查通过。原厂七条格式化路径隔离指令验证通过。本轮未连接相机或格式化卡，未将准入缺口判为此前设备失败的唯一原因。[本版验证](docs/verification_7.1.7/README.md) · [安装与试测](docs/RELEASE_7.1.7.md)

无强制卸载、清空保存队列、关闭外部资源或伪造成功。成功媒体替换后的图库重置只在原 JPEG worker 执行。RAW／Black Ref、校准、原厂格式化结果保持。正在录像等其他真实占用仍遵循原厂拒绝，不为格式化丢弃文件。优先验收两种模式的 XQD 格式化、取消后恢复、完成后保存／回放与 Always On 重准备；实际媒体错误仍需真实结果定位。保留7.1.6旋律线程修复，其发声仍待实机确认。实现入口：`tools/firmware/xqd_format_100/`；`navigate.py --feature storage-maintenance`定位接线和测试。

## 7.1.6交付时记录

**2026-10-15 · 7.1.6 旋律播放线程修复候选，实机待验证。** 7.1.5点击播放会重启；已在原厂AArch64指令中复现普通pthread缺少CThread TLS时的非法写。后台现在只排音符，原厂Buzzer事件线程验证身份后执行发声，不伪造TLS。取消、超时和退休保留在途请求到真实回调确认；立即换曲会等旧音符回调结束。

[IQ4_7.1.6.fwp](deploy/iq4_7.1.6/IQ4_7.1.6.fwp)：P1Linux/IQ **7.01.6**、System **9.01.6**，日期 **2026-10-15**；SHA `f869c91d47c388649728c50385abefe68690faa7e85437e17ad2c7498cf5800f`。189对象两次完整构建逐对象/User/FWP一致，134 hooks、1340原件窗口通过；六组原指令故障与队列检查、50组正式主机及61工具检查通过。安装物证据见[本版验证](docs/verification_7.1.6/README.md)。未访问相机，不宣称已实机修复重启或已听到旋律。

菜单仍为主菜单→系统设置→旋律试播，保留三首短曲、停止、中文/英文与原厂警告优先。原有7.1.4待命修复、RAW/Black Ref与硬件配置保持；XQD格式化暂缓。[试播步骤](docs/RELEASE_7.1.6.md) · [故障及修复](analysis/firmware/melody_99/PLAYBACK_REBOOT_716.md)

## 7.1.5设备反馈及交付时记录

用户实际选择播放后立即重启，该版旋律没有验收通过，不要继续触发。下面保留其交付时的静态/主机结果，它们不覆盖后续设备失败。[设备报告](analysis/firmware/melody_99/DEVICE_REPORT_715.json)

**2026-10-15 · 7.1.5 旋律试播候选，实机待听测。** 新增主菜单→系统设置→旋律试播，包含《两只老虎》《欢乐颂》《致爱丽丝》三个有限单音片段、停止及中英文状态。首次播放才创建后台线程；返回／关闭、原厂警告、拍摄和关机中断。仅用原厂音调接口，不支持音乐文件或在线音乐。

[IQ4_7.1.5.fwp](deploy/iq4_7.1.5/IQ4_7.1.5.fwp)：P1Linux/IQ **7.01.5**、System **9.01.5**，日期 **2026-10-15**；SHA `f3ef594ab1945d9db91db700f0998f927a59f57ddea8ce6eff818024157cc4cf`。189对象双构建/User/FWP一致，50组正式主机和61项工具检查通过；134 hooks、1320原件窗口通过，实际链接后的旧菜单校验覆盖10块共享窗口及36块快捷／透视窗口。尚未在相机发声，音高、连贯性、实际停止／警告／关机及原有功能兼容仍需设备验证。

包含7.1.4待命清理和等待显示修正，XQD格式化仍暂缓。RAW与Black Ref原流程、音频SPI配置、内核和FPGA保持；新增返回／关闭hooks仅改变试播停止，既有窗口只接受本次准确链接分支。[使用与听测](docs/RELEASE_7.1.5.md) · [模块](tools/firmware/melody_99/README.md) · [本版验证](docs/verification_7.1.5/README.md)

## 上一版交付记录

**2026-10-14 · 7.1.4 修复候选，实机待验证。** 修正切回 Original 后旧待命事务可能残留的清理缺陷，并隐藏 Always On 等待机械同步时反复累加的快门秒数。实际曝光、延迟拍摄、Black Ref 和原厂 RAW 流程保留。尚未实机验证；Original 的全部现场异常是否同因仍待确认。

上一版交付后，用户反馈 Always On 已能工作，但计时持续累加；Original 流程异常。本版处理后两项，XQD 格式化按用户要求暂缓。清理退休使用同一状态快照，避免 CM 完成／manager 拒绝与接口线程交错时提前释放。

[IQ4_7.1.4.fwp](deploy/iq4_7.1.4/IQ4_7.1.4.fwp)：P1Linux/IQ **7.01.4**、System **9.01.4**，日期 **2026-10-14**；SHA `d3cd46dcd8c410cfcf6ce1e9b899e9e8bc5d3af4c79a41f649aee31c5d3fe921`。185 对象双构建逐对象/User/FWP 一致，46 组正式主机、61 项工具检查，123 hooks 与 1272 原件窗口通过；新增计时适配器另做原件与 AArch64 ABI 检查。未连接相机。

[安装与验证步骤](docs/RELEASE_7.1.4.md) · [本版验证](docs/verification_7.1.4/README.md) · [上一版用户反馈](analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_713.json)

## 本地音频调查（2026-10-15）

按用户要求追查连续音频输出。已定位原厂 IQ4Buzzer 经 SPI 写 Igloo 的音调参数与启停位，八组原厂函数隔离模拟通过；原厂 Boot 内核 `CONFIG_SOUND` 未启用。尚未找到 PCM 输出、音频采样 FIFO／DMA 或相连的音乐播放电路，因此本地 WAV／MP3 试播条件尚不具备，未产生音乐固件或设备播放结果。不能将这些静态结果表述为硬件绝对不支持音频。详见[调查与复核入口](analysis/firmware/audio_probe/README.md)。本次未访问相机，7.1.4 的实现和验收状态保持。

## 先前版本记录（以下描述保留当时的验证状态）

**2026-10-14 · 7.1.3 修复候选，实机待验证。** 7.1.2的用户读数“拍摄计划不符合，2/2/6”明确指出扩展误拒原厂计划首项6。原厂指令确认这是BlackControl 4对应的正常照片计划，含外部同步等待和普通RAW发布，不是只做维护或黑参考的事务。

本版严格配对class0–3→`[1,9,0,0]`／stage1，class4→`[6,9,0,0]`／stage6；原厂曝光阶段原样传入。RAW成功入队与Done两份收据、取消、未知／黑参考专用计划拒绝以及电源／热保护保留。没有更改Black Ref设置、像素处理或休眠计时。

[IQ4_7.1.3.fwp](deploy/iq4_7.1.3/IQ4_7.1.3.fwp)：P1Linux/IQ **7.01.3**，System **9.01.3**，日期 **2026-10-14**；FWP SHA `cad10e08977a075436b9efa058df0f4185003b2ab43fcaccb42eafc6f051ef8f`。两个独立输出目录各编译184对象，逐对象、User和FWP完全一致；45组正式主机、61项工具检查、8项待命桥接与6项观测桥接通过；122 hooks及1260原件窗口匹配。7.1.3尚未连接或测试相机，不将软件拒绝修正视为持续物理同步验收。

先验证开启但不拍摄时保持Always On，再验证空闲后的首次单次机械触发及连续拍摄；若仍退出，读取末尾两条停止原因记录。[本版步骤](docs/RELEASE_7.1.3.md) · [原厂stage6证据](analysis/firmware/low_latency_preparation_96/STAGE6_CAPTURE_713.md) · [7.1.2实机读数](analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_712.json) · [验证](docs/verification_7.1.3/README.md)

## 历史定位版记录（7.1.2的未知项已由上方新读数推进）

**2026-10-14 · 7.1.2 待命定位版，故障尚未修复。** 用户在前次7.1.1交付后报告首次单次触发已能拍摄，但稍后自动退回Original；开机仅开启Always On、不拍照也能复现。现场为请求／准备1/0、RAW／完成0/1，当前条件已恢复“未观察到阻挡”。这些读数不能证明是休眠计时造成，也不能把累计原厂Arm次数归到当前自有请求。

旧诊断在清理后覆盖失败原因，本版新增双语“上次停止原因”和“停止阶段／字段／值”，首次锁存到下一次成功显式开启。区分原厂中止、环境改变、计划不符、未接入同步等待、缺少完成记录及电源／热保护；未放宽准入或改变等待、RAW和Black Ref。

原厂plan→body→wait指令链两种VirtualReady状态均通过，确认原有参数／作用域检查；不是设备验收。安装物[IQ4_7.1.2.fwp](deploy/iq4_7.1.2/IQ4_7.1.2.fwp)，P1Linux/IQ **7.01.2**、System **9.01.2**，日期 **2026-10-14**。FWP SHA `9216c8a7b613ac67b3e98fecb6962aba72d013e08bdc158637672620470f4e5e`。

下一步只需开机、开启Always On、不拍摄，自动退出后读取末尾两项；不要先重新开启或重启以免清除现场。[本版步骤](docs/RELEASE_7.1.2.md) · [用户反馈](analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_711.json) · [原厂调用链核对](analysis/firmware/low_latency_preparation_96/CAPTURE_WAIT_CHAIN_712.md) · [构建验证](docs/verification_7.1.2/README.md)

验证完成：两个独立输出目录各编译184对象，逐对象、User和FWP一致；45组正式主机、61项工具检查、8项待命桥接和6项观测桥接通过，122 hooks与1256原件窗口匹配。未访问相机，7.1.2设备结果待读数。

## 前次交付记录（以下“待验证”描述为当时状态）

**2026-10-14 · 7.1.1修复包，实机待验证。** 用户补充7.1诊断一直为“空闲／RAW模式不支持／请求与准备0/0”，证明扩展未自动准备。原厂格式映射与指令模拟确认：IIQ16 Extended使用传感器模式1，Sensor+使用2，旧准入只接受0，因此会误拒绝。现验证枚举类型后接受普通模式0/1/2，保留Dual、帧平均、ES/LV、普通拍摄阶段及Black Ref保护，不改RAW格式或电源计时。

同步诊断“不可用”的另一原因也已修正：原厂启动会填入XTrig描述符的寄存器指针和位移，旧检查却要求它们仍是磁盘初始值。只排除这12字节可变字段，保留身份、掩码、寄存器编号、名称和代码检查；真实原厂初始化指令回归通过。

安装物为[IQ4_7.1.1.fwp](deploy/iq4_7.1.1/IQ4_7.1.1.fwp)，P1Linux/IQ **7.01.1**、System **9.01.1**，日期 **2026-10-14**。184对象双构建逐对象/User/FWP一致；45组正式主机、61工具检查、8项待命桥接ABI及6项观测桥接ABI通过，1256原件窗口通过。新增主机用例覆盖普通0/1/2模式、模拟65秒等待、完成重准备、模式中途改变和错误类型拒绝。FWP SHA `79643c3c8e7313f2e0b73d52a527c533dcb6e1a0022aa76cd1810fb0f08ed931`。

**尚未实机验证7.1.1，不声称已解决一分钟后再次需要两次触发。** 首先验证开启后在第一次机械触发前请求／准备已增加，再验证冷启动首张和至少60秒闲置后单次触发。不能用预热触发或第三张成功代替。没有修改屏幕休眠、Working/Idle计时、RAW/黑参考流程或访问相机。[软件原因](analysis/firmware/low_latency_preparation_96/SENSOR_MODE_ADMISSION_711.md) · [7.1反馈](analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_71.json) · [安装与测试](docs/RELEASE_7.1.1.md) · [构建验证](docs/verification_7.1.1/README.md)

## 前版记录

**2026-10-13 · 7.1汇总发布**，P1Linux/IQ **7.01.0**，System **9.01.0**（内部构建7.1.0）。

本版沿用7.0.34功能源码，更新版本及日期并重新完整构建；没有新增实机结果。

7.0.33交付后用户仍报告：冷启动首次机械快门只进入十秒流程，第三次起才可正常单次触发。本轮未读回相机版本或诊断；不能把前两次预热后能拍视为首拍通过。

已修正另一处确定的软件缺陷：待命准入错误读取原厂尚未初始化的通知缓存，现在改读有类型检查的当前LV/XT拍摄请求，保留正在拍摄、最终就绪、原厂明确拒绝后的恢复及Black Ref保护。原厂构造函数八组指令模拟确认该缓存未初始化；同一非零缓存的负对照中旧条件不发准备请求，新条件会发出。这个缺陷与实际首拍故障的因果仍待设备确认。

| 层级 | 结果 |
| --- | --- |
| 静态 | 122 hooks、1254原件窗口；原厂RAW、Black Ref、热保护和LV准入保留。 |
| 主机 | 45组正式用例、61项工具检查、8项AArch64包装器ABI检查通过；另有8组原厂构造函数模拟及新旧准入条件对照。 |
| 构建 | 同一源码根的两个输出目录各完整编译184对象，逐对象/User/FWP一致。 |
| 安装物 | [IQ4_7.1.0.fwp](deploy/iq4_7.1.0/IQ4_7.1.0.fwp)，14654796字节；SHA `682bd6e8d34ac4bdbab7055b4948e9db67f0374937daab3cdcfe51e14d98182c`。 |
| 设备 | 本轮未访问相机；7.1冷启动首拍、后续拍摄及持续待命尚未验收。 |

**首要验收：冷启动后第一次机械快门就拍到有效照片，不依赖预热触发。** 见[测试步骤](docs/RELEASE_7.1.md)、[原件分析](analysis/firmware/low_latency_preparation_96/COLD_ADMISSION_CACHE_7034.md)和[构建验证](docs/verification_7.1.0/README.md)。持续LV与同次机械曝光完整采集仍未实现；读出、Black Ref和重新准备期间仍有忙窗口。

## LV 与机械待命并行调查（2026-10-13）

离线确认：IQ3 Zero Latency进入LV时也撤销准备；IQ4从LV拍摄先停预览、复位capture FSM，再进入拍摄计划。另找到MultiConn外部输入经ExternalTriggerMux到RemoteCapture的原厂路由，但用户PC同步线的具体电气映射、LV下提前准备及当前曝光是否能完整接收仍未证明。不能仅删除LV门控。详见[调查与下一步证据要求](analysis/firmware/low_latency_preparation_96/LV_STANDBY_FEASIBILITY.md)。这是此前离线调查的结论。7.0.32增加观察入口与重准备修复，仍要求退出LV后待命。

另查后背独立PC闪光口：原厂存在明确的flash输出控制和独立MultiConn输入，但未找到该PC口的外部电平检测、输入中断或方向切换契约。能否纯固件改作快门输入尚未证明，不能把输出寄存器回读当作外部输入。[PC接口调查](analysis/firmware/low_latency_preparation_96/PC_PORT_INPUT_REVIEW.md)

## 保留的7.0.28联机结果与其他边界

新增普通新拍 JPEG 联机路径：保存格式为 IIQ Only 时保持原厂 IIQ；JPEG Only 发送所选 4K／24MP JPG；IIQ+JPEG 分别发送 IIQ 和 JPG。卡与联机共用拍摄入队时的设置快照；无卡渲染直接持有本张 RAW 缓存，不伪造卡来源。卡保存、黑参考和 RAW 像素处理沿用既有实现。设置快照不可用时暂停该照片的联机发送，JPEG 失败不退回发送 IIQ。

**最新实测：** 7.0.28 在 Capture One 16.7.7.19 的一次 **4K、IIQ+JPEG、空命名模板**实测已自动保存、入库并显示 IIQ 和 JPG，JPEG为3840×2880。此前使用 `Name and Camera Counter` 时，主机将有效JPEG强制命名为`.iiq`导致入库失败；这个非空模板问题仍存在。 [主机命名原因](analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md)

已通过一次实拍的临时主机兼容设置：在 Capture One 当前会话的 Next Capture Naming 中清空 Format，Sample 显示 `EmptyName`。新照片实际生成 `EmptyName.IIQ` 和 `EmptyName.JPG`，两张缩略图自动入库，JPG可显示；用户反馈未报错。代价是基础命名变为 `EmptyName`。恢复原命名可选 `Name and Camera Counter`，但该设置下JPEG后缀覆盖问题仍未修复。未更换或重建固件；连续拍摄、JPEG Only、24MP、无卡及断线恢复尚未验收。

存储设置→JPEG尺寸新增只读“联机传输”。“电脑已接收”仅代表原厂 IQP 队列确认，**尚不能确认 Capture One 已解码、保存或显示**。普通新拍 JPG 增加拍摄日期、实际尺寸及方向；旧文件不改写。

| 层级 | 结果 |
| --- | --- |
| 静态 | 完整固件1175个原件窗口及116 hooks通过；新增原厂IQP路由与失败重试挂接，RAW缓存和独立编码器有精确版本检查。 |
| 主机 | 41组正式用例、61项工具检查通过，覆盖格式冻结、卡／联机渲染争用、无卡源、部分传输、ACK、失败保留和Exif；主机替身不执行相机像素算法。 |
| 构建 | 两次完整源码构建各180对象、116 hooks；逐对象/User/FWP相同。 |
| 安装物 | [IQ4_7.0.28.fwp](deploy/iq4_7.0.28/IQ4_7.0.28.fwp)，14628899字节；SHA `4a93e8c65b35918457c606b144b3b859a2a5665d790905ceaabba6b7c5f38bb9`。 |
| 桌面观察 | Capture One读卡器导入窗口选JPEG筛选后，19张真实JPG均可识别；旧样本缺少拍摄日期。这个结果不能验证相机USB枚举或新联机路径。 |
| 设备 | 一次4K IIQ+JPEG在空命名模板下自动正确命名、入库和显示通过；非空原模板仍错误改后缀。JPEG Only、24MP联机、无卡、连续拍摄、断线重连、失败退出、Black Ref及关机仍待实测。 |

联机暂不包括独立DE合成图，也不新增通过相机USB枚举历史单独JPG。未确认传出的无卡照片可能仅存在RAM，重启不能作为保照片的恢复方法。短写或异常写入保留一个有界传输上下文并停止继续发送，不伪造成功。

**待命模式的机械同步实测仍待完成。** 主菜单→相机→待命模式提供Original／原版与Always On／总是待命，每次开机回到原版。仅非XF、ES/LV/帧平均/Dual EXP关闭的普通外接机械快门同步准入；真实RAW入队、原厂Done和恢复空闲后再次准备。读出、所需Black Ref和重准备仍有忙窗口，不保证此时触发接收，未证明等同IQ3零延迟。首张、连续触发、取消、热量和耗电仍待测试。[原版本证据](docs/verification_7.0.27/README.md)

保留7.0.26的4K/24MP两张叠加合成及7.0.25的Dual EXP长帧修正。

已完成 [XFSystem 8.03.3 离线组件比较](analysis/firmware/baseline_803_95/README.md)：IQ4 的 19 个组件中仅 User 变化，其他 18 个及整个 XF FWR 与 8.02.0 字节相同；XShutter Code 从 1.01.6 更新为 1.02.1。新 User 为 6.04.4，动态依赖一致，但旧 1045 个地址窗口仅 42 个相同。当前扩展是完整 User 替换，覆盖安装会丢失新版 User 改动，混合 XShutter／配置组合未验收。该调查没有移植或访问相机，生产基线仍为 8.02.0。

[版本说明](docs/RELEASE_7.0.28.md) · [验证](docs/verification_7.0.28/README.md) · [安装与恢复](deploy/iq4_7.0.28/README.md)
