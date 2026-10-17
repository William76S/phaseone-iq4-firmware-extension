# 当前交接

## 7.5.1 · 2026-10-17：单SD JPEG任务与菜单精简

单SD／XQD不可用时，原厂SD RAW发布分支不会设置JPEG pending，而扩展照片记录已入队，造成只有IIQ且尺寸设置持续忙碌。现由已有JPEG worker在确认普通新拍SD RAW已发布且身份匹配后补入原厂JPEG队列；一次性安排，锁忙重试，JPEG Only等待准确RAW文件关闭。4K/24MP共享修复，XQD与双RAW目的地保留原触发。

移除JPEG耗时／质量／状态，以及透视校正预览状态／上张JPEG；质量仍100。补查单SD全部原厂模式选择自动回到Primary；菜单仍列出原厂项目，没有新增灰显。保留7.5动态调频，RAW/Black Ref/校准像素处理未改。

当前交付7.5.1；下一步仅需用户确认单SD IIQ+JPEG生成两文件、保存后尺寸可调。未要求本轮发布GitHub。原件分支和代码定位见[SD完成事件](analysis/firmware/sd_jpeg_118/README.md)，当前发布身份见release.json；以下7.5记录为历史。


## 7.5候选：动态调频持久开关与角度核查 · 2026-10-17

用户要求暂不做设备测量，删除功耗调试界面，只保留动态调频开关并跨正常关机保留。计划包版本 **7.5.0**，用户显示简称 **7.5**，P1Linux/IQ **7.05.0**、System **9.05.0**。本次仍仅修改Linux User，不更换Boot、FPGA或XF机身组件。最终安装物、大小、哈希、完整源码构建和主机结果以本版发布清单及[验证目录](docs/verification_7.5.0/README.md)为准，未完成的检查不能记为通过；当前没有本版实机验收。

系统设置→动态调频只有中英文开／关。`power_policy_117/settings.c`在UBIFS保存独立且有校验的布尔偏好，保留上一份有效备份，原子发布；不保存频率、指针或上一启动策略。首次或无法读取有效配置时关闭。每次开机重新核对当前硬件和工作频率，已绑定的原厂JPEG worker首次等待独立恢复开关，不需要打开设置页、插卡或先拍照片。关机停止运行策略并恢复性能，不把用户已保存的On改成Off。保存／准入／恢复失败不确认切换成功，也不静默抹掉已有选择。

移除独立180秒调试采样控制器与全部功耗读数UI；原`power_diagnostics_116`目录仍容纳小型开关、CPU增量采样和活动观察。只有启用策略才运行单一约1Hz策略线程，只读取CPU和I/O等待；工作资源忙且已经处于工作频率时跳过重复的整份CPUFreq元数据读取。恢复或准备降档前仍核验完整策略和外部改变。慢降快升、切档后采样等待、长采样间隙重计时和未知状态不降频继续保留。

拍摄计划范围覆盖普通RAW、长曝光、Dual EXP、帧平均及独立／追加Black Ref。LV、JPEG、回放计算、联机、叠加、录像有各自性能租约；异步未知／晚到消费者未退场前不能释放。原厂RAW位深、校准、压缩、热保护、待保存计数和关机准入不改，不根据CPU空闲强制断电或关闭传感器／FPGA时钟。本轮没有把前次离线核查中的“可能常驻时钟”直接关掉。

透视校正核查结论：使用本张原厂拍摄准备阶段的姿态元数据，冻结点在完整拍摄计划之前。卡和联机共用快照，后续JPEG处理不重新获取LV角度；“拍摄俯仰”与最近开始JPEG处理照片的结果一致，排队中的新照片尚未开始时仍显示上一张。没有独立传感器时间戳，不能宣称精确曝光瞬间姿态；生产校正逻辑本次不变。[精确指令／主机核查](analysis/firmware/perspective_capture_119/README.md)

本轮不连接相机、不要求用户继续读调试数据。后续必要实机确认是开关冷启动保留、正常摄影／黑参考／LV／JPEG及正常关机；先完成可复现安装包，再交用户自行安装。不要继续旧180秒诊断操作，也不要把7.1.22的533MHz反馈计作7.5的设备验收。[本版说明](docs/RELEASE7.5.0.md)

## 先前离线核查与交付历史

以下条目保留当时的结论和步骤。旧版功耗诊断页、读数和默认关闭行为不再描述7.5当前界面。

## 2026-10-17 待机传感器／FPGA／时钟离线核查

原厂确有传感器立即／约1秒延迟关闭及IMX411实际睡眠／唤醒序列，未证实普通空闲漏关。Boot的四路FCLK驱动成功绑定即持有enable引用，仅remove释放且无PM回调，属于需测量的常驻时钟候选；尚未证明实际PL内时钟传播或引用不必要。另确认User调用PMU release后未检查结果即发布PL actual=false，debug skip也能报告off，因此DVFS资源准入不等于物理断电。HDMI需求可保持GTH，网络需求独立于Working／Idle。

当前7.1.23还有旋律20ms、视频100ms、Original／XF500ms、空JPEG worker600ms检查及调频完整采样，可优先改事件等待／精简采样。未发现正常成功完成后持续编码或可证明的扩展资源泄漏；晚结果／未知释放owner不能强清。下一步先减少无任务唤醒并补原厂资源／时钟只读观察，再决定配对门控，保护拍摄／RAW／Black Ref和原厂唤醒顺序。本轮不接相机、不改生产或新建固件，7.1.23身份不变，功耗／温度收益未测。[证据及复现](analysis/firmware/idle_domains_118/README.md)

## 7.1.23 多档动态调频测试版 · 2026-10-17

**历史安装物：[IQ4_7.1.23.fwp](deploy/iq4_7.1.23/IQ4_7.1.23.fwp)**。P1Linux/IQ **7.01.23**、System **9.01.23**；14969251字节，SHA-256 `b77cb20f5b025dfe4a1be4a42a5be5b025146a7f3abe9c70ae6c7412006ace17`。

自动调频开机默认关闭。原厂资源与扩展任务均空闲、全机CPU≤5%且I/O等待≤1%时，连续约10秒进入首个低档，之后每约20秒再降一级。允许档位从运行时完整表中筛选，约从原可见频率的一半降至四分之一。低档负载超过25%逐级升档，超过50%或I/O等待超过1%恢复原频率；超过5%且不超过25%只保持并重算等待。切档后的混合采样与超过3秒的采样间隙不作为连续空闲证明，避免频率反复切换。

拍摄、Dual EXP、帧平均、Black Ref、LV及已接入的JPEG／联机／叠加／回放／录像工作继续在原工作开始前恢复性能并持有保护；不依赖负载阈值等待。只写scaling_setspeed，原厂热保护、RAW处理和保存准入保留。更低档频率以保守比例模型验收；模型不等于硬件规律，不符合则恢复原频率并停止。失败降档覆盖延迟请求、低档间恢复及原频率读回；未知状态或外部策略改变不继续降档。

两次完整源码构建的203对象、User及FWP逐字节一致；161 hooks、1591原件窗口、68组正式主机与61项工具检查通过，后端／运行时ASan、UBSan和运行时TSan通过。本轮没有设备连接、刷写或GitHub发布；300／400请求档实际频率、全功能稳定性和功耗收益尚未实测。此前533MHz反馈明确属于7.1.22。

下一步：XF在“系统设置 → 功耗诊断 → 自动调频”开启，静置约60–90秒，读取“待机档位”“可见／策略／硬件频率”和“调频错误”；再检查LV／拍摄前恢复。无需先拍照片启动策略。新增“待机档位”0表示原频率，1..N表示从高到低的空闲档；不是相机图像防抖。保存任务未完成仍不允许降档，没有强制休眠或全局后台排空声明。[使用步骤](docs/RELEASE_7.1.23.md) · [验证记录](docs/verification_7.1.23/README.md)

## 前版设备反馈与交付记录

## 2026-10-17 自动调频用户首轮反馈

用户按7.1.22测试流程抄录：档位`299999/399999/599999/1199`，工作／待机`1066/599`MHz，可见／策略／硬件`1066/1066/1066`MHz，降频／恢复`1/1`。末个档位数值可能未抄全，保留原文。根据本版计数条件，这支持一次通过驱动频率读回校验的降频与恢复；599是请求目标，不能当作低档硬件实测值。当前读数已经回到1066MHz，但恢复原因、是否仍正常运行待“调频状态／错误”补充。约300MHz档在列表中，尚未实际切换测试；不据此批准全功能、温度或功耗验收。所装版本／hash未独立读取，本轮agent未连接设备、未改固件。[原始读数与边界](docs/verification_7.1.22/XF_DVFS_USER_OBSERVATION.json)

用户随后补充“原厂资源”`7/7`、“调频错误”`0/0`、调频状态“原厂资源活动中”。最新状态为原厂空闲准入未通过，策略保留／恢复工作频率，非策略故障；不能由该汇总文案区分具体资源占用与读取／一致性未通过，也不能推定CPU高负载或首次恢复的触发来源。

继续静置后，用户报告状态依次变为“检测到CPU工作”→“等待空闲”→“空闲频率生效”；约10–20秒是用户对前段等待的估计，后段未计时。这支持原厂与CPU准入随后自行通过、空闲延时后自动降频；没有持续卡在原厂资源门槛。低档实际三种频率、驻留时长和功耗仍待读数。

用户在“空闲频率生效”时进一步读回可见／策略／硬件均`533/533/533`MHz。结合此前高档`1066/1066/1066`及降频／恢复`1/1`，支持本版约半频的待机切换与一次恢复；`599999`kHz为请求档，低档驱动报告为533MHz。差异的具体底层原因未单独验证，不能把CPU频率减半换算成整机功耗减半。300MHz档、持续驻留、全拍摄兼容及温度／瓦数仍待测试。

## 7.1.22 待机自动调频测试版 · 2026-10-17

**历史安装物：[IQ4_7.1.22.fwp](deploy/iq4_7.1.22/IQ4_7.1.22.fwp)**。P1Linux/IQ **7.01.22**、System **9.01.22**；14967443字节，SHA-256 `e83a048877332748a2dcc8906afbf671d3be32555307eef912b9de658d852c5d`。

“系统设置 → 功耗诊断 → 自动调频”每次启动默认关闭，XF直接使用此入口。运行时读取允许档位，至少连续10秒满足原厂Working／PL／GTH空闲、扩展任务无占用和CPU低负载后，申请不低于原可见频率一半的较低档位；不是按熄屏或固定300MHz降频。原厂资源准入前恢复性能，完整拍摄计划和扩展JPEG／联机／叠加／回放处理／录像持有性能范围直到清理，未完成或未知任务禁止提前降频。空闲CM通知不会打断空闲计时。RAW、Dual EXP、FA、Black Ref处理及保存／热保护逻辑不改。

**原件核查修正：** 此Boot的`scaling_setspeed`读接口返回`policy->cur`，隐藏旧请求不可读。恢复以启用前可见值作为输入，核验已知策略读数及原硬件频率±1%；不能称精确恢复隐藏请求。完整只读观察保留在不支持切换时，菜单显示允许档位与可见／策略／硬件三种读数。只写`scaling_setspeed`；不改governor、电压、频率上下限或持久配置。检测到外部变化让出，恢复失败停策略但不宣称已恢复高频。

两次完整源码构建逐对象／User／FWP一致：203对象、161 hooks、1591原件窗口；68组正式主机及61项工具测试通过。原厂ARM调用桥8场景、五处重叠pins及完整拍摄scope另有针对性检查。本轮未访问／刷写相机，未发布GitHub；实际档位切换、功耗／温度及全功能设备兼容性仍待用户测试。原厂关机准入保留，未实现全局强制休眠或声称所有后台都已排空。

下一步：用户开启后静置约30秒，记录可用档位、工作／待机、可见／策略／硬件频率和降频／恢复次数，再测LV及普通／Dual EXP／FA／JPEG前恢复；无需先拍一张来启动策略。先验证保守档，再讨论300MHz。恢复失败按原厂正常关机重启，不能强清保存任务。[使用说明](docs/RELEASE_7.1.22.md) · [模块与限制](tools/firmware/power_policy_117/README.md) · [验证记录](docs/verification_7.1.22/README.md)

## 以下为历史记录

## 2026-10-17 XF待机诊断用户读数

用户在XF连接下抄录7.1.21诊断页：52次采样／51秒，CPU末次1.2%、峰值34.6%、区间平均11.7%；应用按单核计末次5.0%、峰值91.3%。成功采样的策略频率最低／最高均1066MHz，末次硬件报告也1066，governor为userspace。本轮未观察到降频；这里的“频率范围”不是政策上下限，不能当作已确认锁频。JPEG／联机／叠加／录像末次未见占用，不代表全程或原厂全部任务为空。温度1/2表示路径不可用，不是温度值。

驱动原抄录为`cpufreq-qt`，不擅自替换为原件中发现的`cpufreq-dt`。安装版本／hash未由agent独立读取。XF没有外接机械快门待命选项，测量不要求选择Original或拆下XF。下一步须核实际允许档位／上下限／原请求值及最早工作准入，才做可恢复的频率切换；没有改变设备频率。[用户读数与边界](docs/verification_7.1.21/XF_IDLE_USER_OBSERVATION.json)

**2026-10-17 · 7.1.21 只读功耗诊断测试版，实机待测。** 新增“系统设置 → 功耗诊断”，默认不启动线程，手动开始最长180秒，约每秒采样CPU／应用负载、驱动报告频率与策略，以及JPEG／联机／叠加／录像状态；停止后保留读数，刷新查看。正常关机／过热关机关闭采样准入，已有读取完成后线程退出。

[IQ4_7.1.21.fwp](deploy/iq4_7.1.21/IQ4_7.1.21.fwp)：P1Linux/IQ **7.01.21**、System **9.01.21**，日期 **2026-10-17**。FWP 14886403字节，SHA `0362bbee6965f28f110b5da63599d7c7aa5da352628c697560fd4bb3859360b9`。200对象两次源码构建逐对象／User／FWP一致；159 hooks、1572原件窗口、64组正式主机与61项工具测试通过。本轮没有访问、刷写相机或发布GitHub。

**没有启用自动调频，也没有测得瓦数。** 原厂频率／电压／电源策略、RAW／Black Ref和图像处理参数不因本诊断改变。分别观察的扩展任务并非全局休眠准入：原厂异步RAW、回放、DMA及PL/GTH资源仍未完整覆盖，不能用零计数批准降频或强制休眠；不能承诺当前所有原厂后台任务都已在休眠前排空。下一步先取得Original待机30秒的实际策略、频率、CPU与任务状态，再设计性能恢复和准入。[最短步骤](docs/RELEASE_7.1.21.md) · [模块边界](tools/firmware/power_diagnostics_116/README.md) · [验证](docs/verification_7.1.21/README.md)

## 7.1.20历史交付与前置研究

**2026-10-17 · 7.1.20 JPEG裁切与透视校正兼容修复测试版，实机待验证。** 四项P2已在源码中修复：领取收据锁忙返回原厂重试；渲染前一并取得不可变透视／时间快照，不在RGB阶段再次查锁；卡与IQP共用一次拍摄入队参数；状态以共享照片编号排序，当前角度与失败不会被旧任务或后到成功覆盖。

[IQ4_7.1.20.fwp](deploy/iq4_7.1.20/IQ4_7.1.20.fwp)：P1Linux/IQ **7.01.20**、System **9.01.20**，日期 **2026-10-17**。FWP 14875083字节，SHA `f0a6e76eb5fb81645fd9354e5ae0444296816badb62e59904470cea0b701698c`。196对象两次完整源码构建一致；159 hooks、1572原件窗口、60组正式主机和61工具检查通过。本轮离线未访问／刷写相机，未发布GitHub。

普通JPEG仍先校正再裁切，含4K／24MP横竖与超角保留普通JPEG后裁切。Black Ref分类、RAW位深／像素／压缩、原件hooks不改；JPEG Only仍仅在必需JPEG全部成功后删除准确临时RAW。状态成功不替代保存证据。IIQ+JPEG配对回放可显示原RAW；24MP组合内存余量与真实卡／联机调度需设备验证。[本版步骤](docs/RELEASE_7.1.20.md) · [验证](docs/verification_7.1.20/README.md)

## 2026-10-17 CPU自动调频原件核查

Boot4.00.13内确有CPUFreq→OPP→时钟／PMU的频率切换实现；唯一编入／注册代码为userspace策略，ondemand／conservative／schedutil均未编入。重建并核对34,114符号、实际回调表和调用指令；userspace启动不建立自动负载采样。全量ext2普通文件及独立SquashFS检查未找到常规用户态调频控制者，原厂6.03.21／6.04.4均无常规控制token；开发用时钟重初始化回调是未实现提示，不能等同全部调频驱动缺失。8.03.3包的Boot与旧输入相同。

这是离线结论，没有读取相机实际频率／governor、功耗或设备持久脚本，也未穷尽PMU／R5私有策略，不能据此声称恒定最高频或确定发热原因。另确认默认CPU空闲调用链实际执行WFI，及PMU通知可请求整机挂起；未确认普通待机会自动进入深睡。未改固件／电源／安全／RAW流程，当前7.1.20身份不变。[证据与复现](analysis/firmware/cpu_frequency_115/README.md)

## 2026-10-17 独立联机发热观察（所装7.01.19）

真实IQ4、Original下原厂LV接收148.286秒，9165条记录，平均61.80fps；初末30秒61.69／61.83fps，未见短时持续掉速。主体为1024×764 RGB消息，不是1080p已编码视频。原厂卡温33→观察峰值40°C，不能当SoC温度。没有取得机内CPU、时钟、PS/PL温度或整机功耗，也没有原厂User对照，因此尚不能确定发热来自软件策略还是硬件能效。

本轮仅Capture One单一执行者启动／关闭LV与读取属性／日志；未拍照、刷固件、改电源或安全设置。结束时Ready为是并恢复原工具页。这不是7.1.20实机验收。源码／冻结数值与下一组归因条件见[测量记录](analysis/thermal_20261017/README.md)。

## 7.1.19历史记录

**2026-10-16 · 7.1.19 JPEG裁切跟随比例遮罩测试版，实机待验证。** “存储设置 → JPEG尺寸 → JPEG裁切”新增跟随比例遮罩；选择一次后，拍摄入队时读取当前生效的开关／比例：关闭为完整JPEG，开启为对应比例，透明度和记忆比例不参与。旧固定比例、默认关闭及RAW全幅保持。单次acquire原子读复用现有mode，不读磁盘或原厂UI对象。

[IQ4_7.1.19.fwp](deploy/iq4_7.1.19/IQ4_7.1.19.fwp)：P1Linux/IQ **7.01.19**、System **9.01.19**，日期 **2026-10-16**。FWP 14872411字节，SHA `e10b333e501dc26cba762323a81e7896e2b0fc300822a12b3cf6fb8232a143ca`。196对象两次源码构建一致；159 hooks、1572原件窗口、59组正式主机和61工具检查通过。本轮离线未连接／刷写相机、未发布GitHub。

卡与IQP联机只保存入队时解析好的0..8，不让Follow配置9进入几何。收据锁争用返回原厂7重试；真正缺记录时Follow失败并保RAW，禁止fallback重读后来改变的遮罩。两张叠加使用第二张冻结比例，完整参考／混合、透视先校正、RAW／Black Ref保持。IIQ+JPEG同名回放仍可能显示RAW全幅，需看实际JPG。首次菜单、快速换遮罩、横竖4K／24MP与重启仍需本版实机确认。[本版步骤](docs/RELEASE_7.1.19.md) · [跟随规则](docs/features/jpeg-crop.md) · [验证](docs/verification_7.1.19/README.md)

## 7.1.18交付记录

**2026-10-16 · 7.1.18 JPEG按比例裁切测试版，实机待验证。** 新增独立的“存储设置 → JPEG尺寸 → JPEG裁切”，默认关闭，支持XPan65:24、16:9、3:2、1:1、5:4、7:6、21:9和17:6。居中取最大区域，按照片方向交换横竖比例，不放大；4K／24MP是裁前渲染尺寸。Ratio Mask仍只影响取景，RAW完整画面及原厂RAW／Black Ref处理保持。

[IQ4_7.1.18.fwp](deploy/iq4_7.1.18/IQ4_7.1.18.fwp)：P1Linux/IQ **7.01.18**、System **9.01.18**，日期 **2026-10-16**。FWP 14872251字节，SHA `3a0b7a8a3cdb41fbda7c750d56fe216665ae49572d12f0c53874e306ac064ec8`。196对象两次完整源码构建逐对象／User／FWP一致；159 hooks、1572原件窗口、58组正式主机检查通过。原有延迟／待命182窗口和收据60窗口接受最终User；新增裁切像素、配置、保存／联机、实际JPEG冷回放检查属于离线结果。本轮未访问相机、刷写或发布GitHub。

卡和联机沿用同一张拍摄时冻结的比例。先透视校正、后JPEG裁切；两张叠加的参考和混合仍为全幅，最终合成按第二张策略裁切。失败保RAW并按准确任务清理，不发布未裁切的“成功”JPEG。IIQ+JPEG同名回放仍沿用RAW节点，机内可能显示完整RAW画面；实际JPG已裁，JPEGOnly独立节点按JPEG尺寸回放。设备菜单、卡／联机文件和24MP内存峰值仍待实机确认。[使用说明](docs/features/jpeg-crop.md) · [版本步骤](docs/RELEASE_7.1.18.md) · [本版验证](docs/verification_7.1.18/README.md)

## 上轮调查与交付记录

**2026-10-16 · 原厂Original待机发热审查，尚无省电固件或功耗实测。** 用户说明原厂也热。已从原件确认Idle会释放PL/GTH资源，传感器有独立退场；屏幕关闭不等于全系统挂起。Boot仅编入userspace调频、CPUidle框架关闭（不排除浅WFI），实际频率、Idle达成及物理电源状态待测。当前扩展还存在几处可减少的周期唤醒，不能据此解释原厂热。下一步测实际功耗及原厂资源状态后，再选择有界降频、遗漏客户端释放或细分时钟门控；没有改Boot、FPGA、校准或热保护。交付身份继续为7.1.17。[本轮依据与路线](analysis/firmware/idle_power_111/README.md)

**2026-10-15 · 7.1.17 无卡联机格式切换修复测试版，实机待验证。** 用户确认无卡联机拍完一张后无法再切换三种输出格式。旧卡保存收据在RAM照片节点仍存活时继续计为活跃，导致格式设置一直被保护条件拒绝。本版只在原厂全部存储目标完成后，核对最终目录记录确实没有SD／XQD目标，再退还准确属于该照片、尚无文件或worker占用的卡收据；独立IQP联机任务和拍摄时冻结的格式不改。初次路由没有卡位不代表最终无卡，慢卡稍后补写仍受保护。

[IQ4_7.1.17.fwp](deploy/iq4_7.1.17/IQ4_7.1.17.fwp)：P1Linux/IQ **7.01.17**、System **9.01.17**，日期 **2026-10-15**。FWP 14868619字节，SHA `47f85a4a7c307ab6a8ed0c3a3621da04d042e29526c0c790d40f945d5099d311`。195对象两次完整源码构建逐对象／User／FWP一致；159 hooks、1572原件窗口、56组正式主机和61项工具检查通过。原厂路由四组ARM模拟及真实目录标志查询已通过；这是离线控制流验证，不是设备保存或Capture One接收验收。

无卡JPEG Only也显示原厂Dual EXP／帧平均限制提示；实际RAW处理和Black Ref保持。待命菜单删除同步诊断入口、14项读数及56条专用翻译，保留Original／Always On／Paused in LV及内部生命周期记录。真实卡写入、pending或活跃拍摄仍可阻止格式切换；不强清队列、不取消已入队联机照片。此次离线本地交付，未连接／刷写相机，未发布GitHub。[本版步骤](docs/RELEASE_7.1.17.md) · [原厂路由依据](analysis/firmware/cardless_output_110/NATIVE_ROUTE.md) · [菜单清理](analysis/firmware/standby_menu_cleanup_110/README.md)

## 7.1.16交付时记录

**2026-10-15 · 7.1.16 待命模式兼容性修复测试版，实机待验证。** 用户确认7.1.15的三项显示修复正常；随后报告总是待命下进入Dual EXP或按LV普通快门会变回Original，关机短暂显示Saving 1 of 0。本版在原厂Dual／FA OnShow之前检查待命选择，保留LV暂停期间的选择并拦截普通触屏／XT拍照；已接入录像控制器仍处理开始／停止。关机仅在扩展回调清理延后且原厂两项未保存计数均零时跳过假保存提示，不跳过真实保存或清理。

[IQ4_7.1.16.fwp](deploy/iq4_7.1.16/IQ4_7.1.16.fwp)：P1Linux/IQ **7.01.16**、System **9.01.16**，日期 **2026-10-15**。FWP 14869843字节，SHA `0285af8fccc39e952937de9a7c375dc5349068d3b112fe69c406e15d28d938ea`。195对象两次完整源码构建逐对象／User／FWP一致；157 hooks、1572原件窗口、56组正式主机和61项工具检查通过。最终运行期10组182窗口全部接受；原厂关机指令与生产适配器11组／17次执行通过。

本轮离线，未连接／刷写相机，未发布GitHub。RAW／Black Ref、热保护、实际待存队列与LV退出恢复流程保持。当前测试版入口、待命恢复、录像操作和关机需实机确认；仅去除假Saving提示，不承诺必要清理更快。[操作检查](docs/RELEASE_7.1.16.md) · [验证范围](docs/verification_7.1.16/README.md) · [7.1.15用户反馈](analysis/firmware/standby_entry_109/DEVICE_REPORT_7.1.15.json)

## 7.1.15交付时记录

**2026-10-15 · 7.1.15 待命与延迟拍摄显示修复测试版，实机待验证。** 7.1.14用户照片仍显示Always On秒数、延迟开启时缺图标、Dual EXP／帧平均有实际延迟但无倒计时。本版覆盖真实机械快门控件的三层布局及独立图标绘制；修正普通控件计时字段和原厂Bool对象身份；补齐自定义秒数的图标映射；FA等待首帧时刷新实际可见Start按钮，DE／FA绘制不再把最上层输入焦点当作可见性。输入仍校验准确当前对话框和原线程。

[IQ4_7.1.15.fwp](deploy/iq4_7.1.15/IQ4_7.1.15.fwp)：P1Linux/IQ **7.01.15**、System **9.01.15**，日期 **2026-10-15**。FWP 14869779 字节，SHA `719751e7c263b831612edb8e8591245de73b8d483231c8fe2d5f2f022d3f8bb3`。195对象两次完整源码构建逐对象／User／FWP一致，157 hooks、1572原件窗口、56组正式主机与61项工具检查通过。真实原厂延迟发布→生产票据→按钮绘制→取消→迟到事件→再次到期提交已离线执行；OS计时、队列与绘图边界仍为模拟。

FA取消窗口补齐两个准确已链接的延迟适配器，原厂Abort／设置恢复继续保留。RAW、Black Ref及原采集计时不变。有效Always On隐藏普通／长曝光按钮前景的显示取舍仍保留；Original、Black Ref、真实Delay与LV暂停保留原显示。未连接／刷写相机，未发布GitHub。新版实际像素显示、触摸取消和正常关机由用户验证。[使用步骤](docs/RELEASE_7.1.15.md) · [验证](docs/verification_7.1.15/README.md) · [7.1.14用户反馈](analysis/firmware/delay_ui_108/DEVICE_REPORT_7.1.14.json)

## 7.1.14反馈与交付时记录

下面是7.1.14交付时的离线结果；后续实机报告未通过上述三处界面检查，不能作为设备修复依据。

**2026-10-15 · 7.1.14 延迟拍摄入口与原厂工具耦合测试版，实机待验证。** 用户反馈主界面Delay短按会清零并使图标消失，而原厂Dual EXP／Frame Averaging的后台延迟已生效但没有显示。本版主界面短按、长按都打开同一数值编辑页，不自动清零或切开关；Dual快门和帧平均可见进度文字显示同一原厂计时票据的真实剩余时间。

[IQ4_7.1.14.fwp](deploy/iq4_7.1.14/IQ4_7.1.14.fwp)：P1Linux/IQ **7.01.14**、System **9.01.14**，日期 **2026-10-15**。SHA `f8caa2f6f6caa4dbff6b272ef3823502f93c930b70c5dde7248e1e0e2313c7d9`；FWP 14863435 字节。194 对象两次完整源码构建逐对象／User／FWP一致；155 hooks、1538 原件窗口、55 组正式主机及 61 项构建工具检查通过。本轮离线，未连接／刷写相机，未发布GitHub；实际入口、两工具倒计时、取消／继续拍摄和正常关机待确认。[使用与试测](docs/RELEASE_7.1.14.md) · [本版验证](docs/verification_7.1.14/README.md)

没有新增第二个延迟timer：UI只读现有原厂XI剩余计数，通过真实TimeToCapture通知及原UI dirty链刷新。帧平均首帧尚未提交时，原Stop／Abort先绑定同一代取消票据，并在UI动作中立即通知准确原厂FA Abort；XI随后停止原TCDelay timer、清Remote并吸收迟到事件，必要时重试准确Abort通知。原厂FA线程及其500ms恢复流程负责恢复原设置，不伪造完成。已提交曝光和已有帧的Stop／Abort保持原厂行为；RAW、Black Ref、Ready及采集流程不改。保留7.1.13的Always On前景显示取舍和全部既有功能。

## 7.1.13交付时记录

**2026-10-15 · 7.1.13 Always On快门前景绘制修复候选，实机待验证。** 用户安装7.1.12后仍报告快门图标与计数持续；上一版的秒数问题没有实机解决。静态检查未发现旧pin／hook自冲突，新版改在原厂按钮完成底图绘制后，按实际有效Always On状态一次跳过前景小快门图标与数字／elapsed文本，不再依赖短暂请求／拍摄主体policy。

[IQ4_7.1.13.fwp](deploy/iq4_7.1.13/IQ4_7.1.13.fwp)：P1Linux/IQ **7.01.13**、System **9.01.13**，日期 **2026-10-15**。SHA `6b049f678c1272dfc3aa9cb3eb3feeb28c4e7a4ead88081ab6207a0075f7fe13`。192对象两次完整源码构建逐对象／User／FWP一致；145 hooks、1478原件窗口、53组正式主机及61工具检查通过。未连接相机，本版实际按钮显示、机械触发及正常关机待确认。[使用与试测](docs/RELEASE_7.1.13.md) · [本版验证](docs/verification_7.1.13/README.md)

**显示取舍：有效Always On期间，普通曝光和长曝光的按钮图标／秒数也隐藏；Black Ref、Original、真正的Delay Capture及LV暂停时保留原厂显示。** 170px主快门保留原厂底部圆形按钮，跳过独立前景；100px小按钮的底图与前景使用同一资源ID，未经像素检查，不承诺底图中的图形也消失。绘制gate验证原厂parent／child／state DTO、非延迟状态和TimeToCapture≤1000ms，前后复核模式；异常保留原厂绘制。不写UI计时缓存、DTO或采集timer；旧两个formatterhooks撤回为原厂。保留7.1.12延迟入口／取消、7.1.11竖拍JPEG及其他既有功能。

## 7.1.12后续反馈与交付时记录

用户安装7.1.12后仍报告Always On快门图标和计数持续，秒数显示未实机修复。以下保留7.1.12交付时的离线结果，不代表后续设备成功。

**2026-10-15 · 7.1.12 快门显示与延迟拍摄修复候选，实机待验证。** 用户反馈拍摄主界面的Delay Capture快捷入口为空页、Always On仍出现快门符号及累加秒数（截图17s），且延迟倒计时无法取消。本版将主界面快捷入口接到与相机菜单共用的数值编辑器，并补齐原厂快门按钮优先绘制数字DTO的第二条秒数路径。隐藏只按准确自有待命请求／主体作用域生效；原厂显示DTO及采集计时不改。

[IQ4_7.1.12.fwp](deploy/iq4_7.1.12/IQ4_7.1.12.fwp)：P1Linux/IQ **7.01.12**、System **9.01.12**，日期 **2026-10-15**。SHA `584c5761c1657f8a6411bfc4e10e1dde1ed77fe0ea070237e29c7806038c63e5`。192对象双完整源码构建逐对象／User／FWP一致；146 hooks、1471原件窗口、53组正式主机及61工具检查通过。本轮未连接相机，主界面延迟编辑、Always On显示、取消／到期／下一次拍摄与正常关机待实机确认。[使用与试测](docs/RELEASE_7.1.12.md) · [本版验证](docs/verification_7.1.12/README.md)

原厂TechCam 2–30秒倒计时等待阶段，再短按一次同一快门可请求取消。原厂owner计时事件与到期提交原子裁决，取消时停止该原厂计时器、恢复剩余时间显示并清除该输入请求；迟到旧事件由取消代次记录吸收，不重新拍照。原厂到期已提交后的曝光不能撤回；RAW、Black Ref、Ready及真实拍摄流程保持。Always On的实际后段长曝光、Black Ref、真实Delay Capture和Original计时保持；静态快门符号保留。保留7.1.11竖拍透视保存和之前全部功能，设备效果仍待确认。

## 7.1.11交付时记录

**2026-10-15 · 7.1.11 竖拍透视 JPEG 保存修复候选，实机待验证。** 用户反馈竖拍开启透视校正并选择24MP仍不保存JPEG、红灯持续。已确认旧收据在RAW入队时读取尚未由原厂PhotoManager初始化的节点方向：现在先冻结本张俯仰和开关／焦距，待原厂目录节点准备完成后，按原厂异步对象及锁的合同冻结方向一次；卡与联机后续重试沿用同一照片快照。

[IQ4_7.1.11.fwp](deploy/iq4_7.1.11/IQ4_7.1.11.fwp)：P1Linux/IQ **7.01.11**、System **9.01.11**，日期 **2026-10-15**。SHA `cdecea9061094af790df9ebf2548a227ca834dbea2ca5d2848bcc10c19137fac`。190对象双完整源码构建逐对象／User／FWP一致；140 hooks、1444原件窗口、51组正式主机及61工具检查通过。本轮未连接相机，竖拍4K／24MP、JPEG Only／IIQ+JPEG保存及正常关机待确认。[使用与试测](docs/RELEASE_7.1.11.md) · [本版验证](docs/verification_7.1.11/README.md)

补齐24MP已完整渲染但原厂后续返回7的终止语义：仅在准确自有任务、完整消费者结束和像素覆盖均成立时，按失败保RAW并交既有owner清理本张pending；真正编码前IFM繁忙仍重试，迟到／未知占用不强清。有效角度超出可校正范围时保存未校正的普通JPEG，明确显示未校正状态；元数据／身份、内存和真实写卡失败仍按失败处理。目录拒绝／异常后的清理锁争用保留失效票据，后续退场保RAW，不遗失资源串号。保留7.1.10的LV退出自动恢复待命、7.1.9秒数显示及所有既有功能。原厂RAW、Black Ref和校准处理未改变。

## 7.1.10交付时记录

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

以下旧版记录用于解释前序问题，不代替顶部最新结论。

## 下一步与边界

7.0.33交付后用户报告第一次机械快门仍只进入10秒流程，第三次起正常；本轮未读回精确版本或诊断。第二张红三角来自此前报告，最新消息没有重新描述第二张文件。完整记录见[用户反馈](docs/verification_7.0.34/PREVIOUS_DEVICE_REPORT.json)。

**主目标是第一次触发即有效出片。** 先测非XF、ES关、LV关、普通拍摄、延迟关闭，保留原Black Ref。不要求空放两次预热；若首次仍失败，记录触发前后的拍摄阶段、准入、请求／准备、RAW／完成。同步诊断新增当前请求/XT请求/整机未就绪/拍摄模块未就绪的双语区分。首张有效后再测第二张、Original退出和正常关机。

[缓存证据与剩余门控审查](analysis/firmware/low_latency_preparation_96/COLD_ADMISSION_CACHE_7034.md)链接原厂构造函数八例模拟与可复现负对照。新旧条件在同一非零缓存下分别发出1/0次请求。注意普通RemoteCapture不填此缓存，故缺陷已确认，但它是否解释用户“第三次后正常”的具体因果未查实，不能宣布实机修复。

接口线程开机即启动，wait hook不依赖首次拍照，Original下也最多500ms轮询。原厂CameraTrigEvent每次完整设置虚拟握手，不必先物理触发一次初始化。不得绕开manager直调CameraTrigEvent或伪造Done；普通计划、原厂追加Black Ref、RAW及完成收据门控保留。

同步诊断是软件通知计数；Connector Sync包含0/1发布，不等于上升沿数，Arm to Sync不是电气Ready时延。持续LV与同次完整机械曝光尚未接通；读出、Black Ref和再次准备仍有忙窗口。

## 交接阅读顺序

新开发者从[接入指南](docs/AGENT_START_HERE.md)与[AGENTS](AGENTS.md)开始，用 `python3 tools/repro/navigate.py --feature jpeg` 查当前生产源、连接点和正式测试。仓库是自行编写扩展加精确原厂二进制，不含原厂完整源码；目录编号是研究阶段，不代表固件版本。

## 7.0.30准入修复（历史）

**7.0.30 · 2026-10-13 · Always On准入修复。** 182对象两次完整源码构建逐对象/User/FWP一致，119 hooks和1226原件窗口通过，43组正式主机及61项工具检查通过。未访问相机，本版实机验收待完成。 FWP SHA `bd6a22884b67a0eba57d7d7b1b8b65b24e9b85943b70ea4a33bebbc04e696ac8`。

用户旧版反馈Always On选中、ES关闭后仍走10秒超时，继而Original；所装精确版本未提供。见[新证据](analysis/firmware/low_latency_preparation_96/IQ4_ADMISSION_FIX_7030.md)，不得把Original反推为曾成功owned。500ms连续静默会被消息打断；CM8112是LV恢复历史，退出后可残留。只删除该gate不够，Done会复活LV且绕开旧关机计数。

当前live_view_off保留真实运行/request门控，准备/重准备且全部就绪时1ms空队列探测。新BL `0x8f7a2c → iq4_standby_resume_lv_96`只对txn3、CM/I/thread绑定一致及当前LVoff跳过恢复；不写8112。CM位1、interface位4、closed位2共用原子入场，允许并发，shutdown等待两者，异常释放对应位。Ordinary plan、BlackRef分类和snapshot ABI未放宽。原I400仅ResetRemoteCaptureTimer，并非独立10秒capture上限。

下一步用户按[本版说明](docs/RELEASE_7.0.30.md)做15–20秒待命后镜头机械释放、第二张、Original取消与正常关机；不要启动另一设备执行者或全局取消超时。未证明IQ3零延迟、电气边沿时序或连续稳定。

## 7.0.29延迟编辑器（历史）

**7.0.29 · 2026-10-13 · Delay Capture数值编辑器。** 两次完整源码构建182对象、118 hooks、1222原件窗口，逐对象/User/FWP相同；43组正式主机与61项工具检查通过，本版没有设备访问或实机验收。入口仍为原厂两处Delay Capture，页面中央左右箭头、Off/1–30秒和同页Apply；退出不应用不写入。下一步用户安装确认显示、触屏/实体键、30秒、关闭、退出不保存与正常关机重启。

用 `python3 tools/repro/navigate.py --feature delay-capture` 定位 `tools/firmware/delay_capture_98/`。两处原构造BL `0x4eeb50/0x4f3bec` 保留原leaf订阅，接管children/activation/value；后端绑定命名UInt原属性，使用原getter/setter，不改存储schema或定时器。Apply后RAM读回并不证明已持久化；原<=1000ms的RemoteCapture分支需要实际时序确认，不能写成完整定时实测。旧版回退先在新页应用0/1/2/3/4/8秒之一。原件证据见[Delay Native](analysis/firmware/delay_capture_98/BACKEND_NATIVE.md)，交付见[7.0.29](docs/RELEASE_7.0.29.md)。

## 7.0.28联机结果（保留，不代表当前版本重新实测）

**7.0.28 · 2026-10-13 · 普通JPEG联机测试版。** 两次完整构建180对象／116 hooks逐对象及User/FWP相同，41组正式主机、61项工具检查通过。生产身份以[release.json](tools/repro/release.json)为准；构建阶段未连接相机，随后完成下述一次空命名模板4K IIQ+JPEG自动收片；其他组合未验收。先读[本版说明](docs/RELEASE_7.0.28.md)、[模块](tools/firmware/tether_jpeg_97/README.md)和[验证](docs/verification_7.0.28/README.md)。用`navigate.py --feature jpeg`或`--feature output-policy`定位，不另起一套卡文件路径。

**7.0.28 联机实测后续（2026-10-13）：** 7.0.28 在 Capture One 16.7.7.19 的一次 **4K、IIQ+JPEG、空命名模板**实测已自动保存、入库并显示 IIQ 和 JPG，JPEG为3840×2880。此前使用 `Name and Camera Counter` 时，主机将有效JPEG强制命名为`.iiq`导致入库失败；这个非空模板问题仍存在。 主机日志保留传入`.JPG`及属性`0x012F00BE=JPG`；上层`CaptureManager`依据Phase One provider身份覆盖后缀，不是相机传错JPEG文件格式。见[后缀覆盖](analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md)与[IQP格式信号边界](analysis/firmware/jpeg_host_transfer/IQP_FORMAT_SIGNAL_7_0_28.md)。没有为此改固件或重建；7.0.28的二进制/哈希保持。

已通过一次实拍的临时主机兼容设置：在 Capture One 当前会话的 Next Capture Naming 中清空 Format，Sample 显示 `EmptyName`。新照片实际生成 `EmptyName.IIQ` 和 `EmptyName.JPG`，两张缩略图自动入库，JPG可显示；用户反馈未报错。代价是基础命名变为 `EmptyName`。恢复原命名可选 `Name and Camera Counter`，但该设置下JPEG后缀覆盖问题仍未修复。未更换或重建固件；连续拍摄、JPEG Only、24MP、无卡及断线恢复尚未验收。 本次成功是新拍文件、自动缩略图及选中JPG显示的直接证据，不再只是上次副本预览。下一步检查连续收片及其他模式，不能推广为全部联机验收。不再重复更改相机文件名、Exif或猜测IQP格式枚举来绕过同一个主机覆盖。

普通拍摄入队时，在既有`jpeg_only_retire_75/receipt.cpp`冻结同一份格式／尺寸策略供卡和联机使用，同时复制准确node、RAW、metadata、capture number、拍摄日期及透视设置。IQP store worker持有node期间，`tether_jpeg_97/render.cpp`通过原厂IFM独占锁和缓存RAW私有请求渲染4K／24MP，独立codec及有界JPEG内存；不借用卡task的encoder，不要求卡路径。卡渲染和联机渲染在同一IFM串行，已增加争用时保留卡待办的回归。

`router.cpp`把IIQ Only交原厂serializer；JPEG Only不发RAW，Both先准备JPEG再依次发送IIQ/JPEG。仅准确普通收据进入新路径，Black Ref与其他原厂类型保持。设置不可用时暂停该普通照片的IQP传输，不能退回RAW。保留每目标已确认阶段，重试不重复发送已确认IIQ；失败不伪造storage success或授权删除唯一RAW。`transport.cpp`短写／异常时保留有界自有块并停止后续发送，调用方JPEG内存与native借用解耦。

`jpeg_metadata_97`对普通新拍卡存及联机JPG补Exif日期、方向与真实尺寸，时间来自本张metadata，不能用导出时钟或猜时区。已有Exif不覆盖，源entropy不改；DE合成已有缩略图契约保持。Storage Setup→JPEG Size→Tether Transfer是只读状态，ACK只到原厂传输队列，不证明Capture One保存文件。桌面读卡器UI已检查19张真实JPEG都能显示，旧样本缺拍摄日期；这与相机USB枚举历史JPG、IQP新拍传输是不同入口。

后续仍只由唯一设备执行者串行测试：先验证空命名模板连续收片，再有卡4K JPEG Only、Both、IIQ Only，以及24MP、无卡、断线／拒收、连续拍摄和关机；分别记录协议ACK、电脑实际文件、可解码图像。未传出的无卡照片可能只有RAM，不能重启当作保照片的恢复。独立DE合成图联机发送与历史单独JPG相机USB枚举未接入。不要把本版主机结果写成相机验收。

## 保留的待命模式与历史结果

**7.0.27 · 外部机械快门持续待命测试版。** 已接入生产并完成176对象/114 hooks的两次完整构建。入口为主菜单→相机→待命模式，Original／原版、Always On／总是待命，每次开机默认原版。用户使用官方10-pin→PC同步线，已确认原厂ES关闭、先点虚拟快门后释放机械快门可保存；该版交付时持续待命尚未实机；后续10秒超时反馈与7.0.30修复见顶部当前候选。

先读[模块实现](tools/firmware/low_latency_preparation_96/README.md)、[本版](docs/RELEASE_7.0.27.md)和[验证](docs/verification_7.0.27/README.md)，用 `navigate.py --feature mechanical-standby` 定位接线。不能恢复为报告阶段或重做IQ3字段调查。已实现的关键点：接口线程保留全部原厂事件；原厂普通计划[1,9]、非XF、ES/LV/FA/Dual EXP关闭；100ms切片等待同一个真实快照；原厂取消清理；正向RAW入队+Done+空闲后重准备。CM整个事件回调参与退出计数，普通关机在回调活动时延期，原厂manager线程继续服务并重试；热保护立即沿原厂执行。收据位于现有jpeg_only_retire_75/receipt.cpp，后端存数字身份，不保留已转交的ImageNode。

下次应直接让用户安装并测试：开Always On后不再点虚拟快门，隔数十秒释放机械快门；保存完成再拍第二张；切Original取消；正常关机。需确认真实触发、完整RAW/Black Ref、重启Original和状态退出。读出/Black Ref及重准备有忙间隔，未证明IQ3电气时序等效。若拒绝准备，检查具体原厂计划/环境，禁止全局取消超时、固定BlackControl或盲目循环RemoteCapture。S+0x2800是delay DTO，当前值在+0x28c0，旧vtable误读已在交付前修正。没有连接设备、修改PIN或校准。

**7.0.26 · 2026-10-12**：DE合成跟随4K/24MP。`capture_capacity_70/storage_runtime.cpp`直接传入当前原厂RGB，移除`jpeg_8k_80/downsample`生产对象；`double_exposure_core_75`与`double_exposure_mix_74`支持5660×4245，所有pair共享72,080,100字节首图预算。次图只借用，在首图自有副本中合成，普通图与RAW保持。34组主机、61工具检查和173对象/101hooks双构建通过，尚未实机；先读[本版](docs/RELEASE_7.0.26.md)与[资源规则](docs/RESOURCE_LIFECYCLES.md)。发布工具现按登记ID集合核对对象，允许删除模块留下空缺，保留原角色和逐对象哈希检查。下一步让用户确认24MP DE实际保存尺寸、回放、连续配对和关机；不需要重开8K研究或连接相机。

新增 [8.03.3 基线调查](analysis/firmware/baseline_803_95/README.md)：生产仍基于 8.02.0，不把 8.03.3 作为可替换输入。实际新包只有 IQ4 User 和 XShutter Code 内容变化，IQ4 18 个非 User 组件及整个 XF FWR 相同。旧原件窗口 42/1045 在新 User 原 VA 相同；这不是函数语义映射。尚未移植或实机测试，不能把7.0.25覆盖新版User称为保留8.03.3修复。

**7.0.25 · 2026-10-12**：修正Dual EXP将长曝光负tick夹成0及base×ratio≤1秒的错误限制。初始帧保留原厂readout/shutter边界；长帧允许超过1秒，+5EV=32倍，继续原厂量化和采集。普通秒数查询域为−156..166，Bulb端点仅查询时归一至普通长端点，不写原厂长配置；32倍乘积在该域内。34正式主机组、57工具测试及双构建通过；本版未实机。先读[修正依据](analysis/firmware/dual_exposure_limits_93/README.md)、[版本说明](docs/RELEASE_7.0.25.md)。原厂表0.8×32→约25秒、1×32→30秒，不能把目标物理乘积当作最终显示档位。

**7.0.24 · 2026-10-12**：用户最新明确确认“7.0.24已经解决拉正了”，见[实机反馈](docs/verification_7.0.24/DEVICE_USER_REPORT.json)。此前JPEG Only回放未拉正的报告保留为历史。本版修复零俯仰直通也报已校正、菜单误显示LV角度两项状态问题，显示JPEG worker实际取得的本张角度；原角度来源和像素变换未改。用户确认功能成功，但此前图像异常的具体原因仍未独立查实，不推断成某个状态修改必然修好了像素。后续检查剩余兼容性，无须重复索取已完成问题的诊断读数。

**7.0.23 · 2026-10-12**：用户明确要拍摄后自动拉正、只要俯仰，不要滚转。当前已将普通JPEG的编码输入接到可选独立RGB重采样，保留左侧图标/105mm、双语状态。主机通过，实机未测试。详见[模块](tools/firmware/perspective_90/README.md)与[本版](docs/RELEASE_7.0.23.md)。

关键原件发现：`795ab4`读group+1a8的roll/pitch，`rev64`交换后存cm+2294/+2298；`79ce78`从cm+2278复制24e8字节到本张metadata。故payload+1c为本张pitch。既有enqueue收据在这之后冻结pitch、enabled/focal；禁止回退到当前LV角度。独立输出最大72080100字节，原RGB只读、同步RAII释放，原厂质量100编码、全部目标发布后才可退RAW。仅正常150MP横向；原RAW和DE合成不变。测试包含身份变更/重复重试、零角度、失败保RAW、有界采样及原厂指令模拟。下一步设备确认俯仰正负、输出画质、4K/24MP速度、连续拍摄、双卡和关机；不能把主机证据标为相机验收。

以下保留7.0.21的入口修复依据：

**7.0.21 · 2026-10-12**：用户照片显示左侧只有原厂WB/Auto，透视入口仍未创建。左侧原厂`0x4b7548`构造的是VT `0xb86a10`的IconButton，`+0xa0`指向VT `0xb848f0`的IconControl，后者`+0x80`才是图标资源。旧适配器误用了右侧菜单按钮VT `0xb8c7b0`及其直接资源字段。现在按入口分别严格检查；未放宽右侧类型，增加两个构造窗口。

`tools/firmware/perspective_90/emulate_left_shortcut.py`执行原厂构造前缀和最终User中的完整快捷入口包装器/适配器：旧7.0.20拒绝，新版追加150×80控件，蓝点/角标使用正确原始资源，重复调用不重复插入。调用者LV栈槽和原厂append先执行也验证。父子挂载、菜单事件注册等为明确主机边界；不能代替LCD和物理触控。下次实机先看左侧建筑图标，再看Auto标尺动态布局、短按蓝点和长按焦距页。见[本版](docs/RELEASE_7.0.21.md)。

以下为7.0.20修复，仍包含在当前版：

**7.0.20 · 2026-10-12**：修复新增LV图标全部缺失。`ratio_quick_pins_01`中的`0x4e12c8/152`窗口覆盖`0x4e12f8`，该处已由JPEG Only模式门控改为调用`iq4_capture_mode_show_79`。所有快捷入口的`iq4_display_quick_pin_77`仅认识grid挂接，故拒绝这个窗口；录像与叠加还有依赖前序按钮的布局门控。当前仅接受该精确原指令到本次链接目标的BL，其余窗口字节仍严格检查。

旧主机快捷入口替身直接返回pins成功，固件整体检查又会替换所有登记hook，因此两者都未执行真实的运行时准入条件。新`check_linked_shortcuts.py`在主机编译并执行生产C条件，输入最终User的实际窗口；旧条件在已交付7.0.19确定拒绝，修正条件通过。`test_pins.c`已纳入正式用例并增加逐字节负对照。仍不是相机显示或触控验收。见[本版](docs/RELEASE_7.0.20.md)。

以下保留7.0.19功能范围：

**7.0.19 · 2026-10-12**：透视辅助测试版。LV左侧原WB/Auto纵向stack最后追加150×80建筑图标，短按蓝点开关，长按独立原厂popup设置焦距。保留原第三曝光标尺的动态可见布局，完整四项最大高度480。新增BL@0x51924c，原厂append先执行；清理复用既有LV析构入口。没有第二个Live View Settings入口。

角度是原厂水平仪使用的缓存roll/pitch（度）；按有类型校验的LV→level→OrientationGroup读取。手动焦距、名义53.4×40.0mm、零移轴针孔模型；仅14204×10652域、正常横向非放大。Ratio Mask优先。没有保存图像变换、RAW元数据、持久配置或相机访问。两项状态配置均重启重置。实机角度方向、布局和触控尚未验收。

源码和17个新增pin窗口的依据见[perspective_90](tools/firmware/perspective_90/README.md)；导航`--feature perspective-guide`，正式测试新增display/menu/left-shortcut三组。构建和设备验收边界见[本版说明](docs/RELEASE_7.0.19.md)。

以下为保留的7.0.18白平衡步进说明：

**7.0.18 · 2026-10-12**，P1Linux/IQ7.00.18、System9.00.18。手动白平衡新增“步进”子菜单：色温10／50／100 K，色调0.1／0.5／1；两个原WB入口各有独立UI对象，共用步进及草稿。默认100 K／1，步进选择仅保留本次开机。全部整型色调接口自此采用十分之一单位，范围−300…300；原厂RGB及备份格式不变。成功Apply后仅在C3 RGB一致时返回精确草稿，避免逆换算漂移。当前未连接相机，设备小步进和显示待验收。

以下是保留的7.0.17吸管说明：

**7.0.17 · 2026-10-12**，P1Linux/IQ7.00.17、System9.00.17。新增原WB设置的“选择时：当前值获取 / Pick: Get current values”。两个菜单树各有自己的只读子页，共享上次取样RAM记录。原厂LV完成事件取专用RawWb+0x4a8的HFA返回，回放完成事件在原shared handle释放前复制有效RGB。自动保存Off也记录；不新增属性setter、队列通知或文件写入。使用原厂局部转换器，Kelvin保留整数，tint显示一位小数；这是模型近似，不是测色仪读数。重启显示尚未取样，不用Manual草稿或预设冒充。见[接口及状态](analysis/firmware/wb_pick_readout_88/README.md)。本版无相机访问；下一步分别验证LV/回放取样、自动保存Off/C1/C2、预设切换后的记录稳定和中英文。保留所有7.0.16修复。

以下为保留的7.0.16说明：

**7.0.16 · 2026-10-12**，P1Linux/IQ7.00.16、System9.00.16。JPEG worker先进入无待办的无限等待，后到的卡通知只设置标记，导致首拍才补扫。现在使用原厂有限等待检查后到请求，不返回NULL给原厂事件消费者。冷扫描也为已验证的同名JPEG补bit16，保留原IIQ节点、元数据和RAW位；不新增重复JPG项。[根因和负对照](analysis/firmware/jpeg_cold_wakeup_87/README.md)。本版无实机连接；应开机等待卡就绪后直接检查回放，不以先拍一张代替冷启动验收。

以下为保留的7.0.15比例扩展：

**7.0.15 · 2026-10-12**，P1Linux/IQ7.00.15，System9.00.15。新增横向17:6比例遮罩；两个完整构建各174对象/98 hooks，1015个原件窗口通过，29组主机回归通过，User/FWP一致。未连接相机，实机显示及重启保存待确认。

比例模式ID8追加在原ID0–7之后，菜单/保存/绘制共用`IQ4_RATIO_MASK_MODE_COUNT`；共用缩放、辅助线和透明度路径，未改RAW/JPEG/视频像素。具体源码用`navigate.py --feature ratio-mask`定位。降级时须先保存旧比例，再修改一次透明度，使备份也不含ID8。[本版验证](docs/verification_7.0.15/README.md)、[安装与降级](deploy/iq4_7.0.15/README.md)。

以下为保留的7.0.14白平衡及提示修复：

7.0.13用户照片说明父页可见，数字页为空。新增原厂字体查询和绘制准入仿真证实字体ID0返回NULL，原有host mock未覆盖。现在字体5、原厂箭头stepper与具体参数标题接通。自动保存DTO仅C1/C2；LV/回放getter阻止旧target7覆盖Manual，不做启动持久迁移。提示页只改其自身次级按键VT+0x80，键0关闭最上层该提示，原厂其它窗口不受影响。

参见[修复和精确ABI](analysis/firmware/manual_white_balance_ui_fix_86/README.md)、[本版验证](docs/verification_7.0.14/README.md)、[release.json](tools/repro/release.json)。旧7.0.12运行时/网格修复记录保留原身份，不把局部仿真当真实画面或WB转换验收。

## 手动白平衡生产接线

`tools/firmware/manual_white_balance_84/`分转换、后端、UI、备份四对象；用 `python3 tools/repro/navigate.py --feature manual-white-balance` 读取当前recipe/hook/正式测试，不照搬阶段号作为版本。

- 原厂两个WB设置树共用数据，但不能把同一控件挂两个父节点。LV与IQ Settings各有resident子页，共用草稿。2500–10000 K/10、50、100 K，色调−30～+30/0.1、0.5、1；数值编辑不写设置，Apply才提交。Custom3选项名称Manual／手动，当前模式与选择网格显示K。
- 三个原厂构造hook捕获UI/raw settings、初始化转换器和WbCustomHandler的原厂SettingsHandlers队列。原厂WB通知异步入队；整个typed enum/current/Custom3事务必须在该队列运行，然后经独立UI队列刷新。Apply返回2是pending，最终1只证明RAM读回；没有存储ACK。
- 转换只使用原厂传感器表、现有R/B因子和独立局部上下文；native tint=界面值×−0.001。单色／未知/数值失效拒绝。逆转换只给最近10 K/0.1色调近似；原值无法显示时可提供明确未应用5000 K/0草稿，不自动提交。
- 首次setter前必须原子保存原模式/current/C3的44字节私有快照；有效原件不覆盖、真实UBIFS/目录/inode验证、文件和目录sync必须成功。partial notification、回滚未知等sticky hold拒绝后续写入。Custom1/2状态保持包含在延迟回调fixture中。
- 原厂LV/JPEG/新拍IIQ拍摄WB消费者已静态追踪，但未实机执行。RAW像素、校准、位深、Black Ref、压缩保留。不要把host RGB算法替身或队列fixture当相机图像/持久验收。

[功能指南](docs/features/manual-white-balance.md)、模块README和[本版说明](docs/RELEASE_7.0.14.md)包含入口、单位与恢复边界。首次安装前另存XFSystem.set；私有快照不是已验证恢复工具，回装旧固件不撤销存储过的WB参数。下一步先验证LV/拍摄WB/重启保存，再回归既有功能。

## 保留的7.0.11修复

- `tools/firmware/stock_jpeg_gallery_55/cold_scan.inc`由`tools/firmware/double_exposure_gallery_78/gallery.cpp`接入：冷启动补扫原先追加`/*.*`，而原厂FindFirst对原样目录执行stat/opendir，不接受此通配符路径。改为只传当前照片目录，自行筛选JPEG；同时验证真实搜索句柄，失败保留重试，不把非零返回当成空图库。目录身份仅比较有效字符串和终止NUL，不要求NUL后的内存不变。保留1024候选与每批最多4次探测，不扩展到全卡历史目录。旧host mock错误接受通配符，现用真实临时目录验证stat/opendir/readdir合同；[同测试旧源码负对照](analysis/firmware/jpeg_cold_scan_83/HOST_NEGATIVE_REGRESSION.json)确定性失败，修复后34场景通过。
- `tools/firmware/capture_mode_coupling_79/`：原厂MessageDialog使用800×480逻辑canvas，旧代码隐藏左图标但没有重排，文字仍在偏右／偏下区域，renderer也不自动换行。现重定位已有panel、label与128×128确认目标，中英文分别三行／两行，隐藏无意义的#000页脚；不重复attach，原厂显示投影、确认observer和关闭事件保留。模式门控不变。

安装后优先验证已有JPEG Only和`DExxxxxx.JPG`冷启动重新入库，以及中英文提示完整显示／确认可用。文件原件不改，RAW和Black Ref流程不改。实际细节查[本版说明](docs/RELEASE_7.0.11.md)与[冷启动扫描依据](analysis/firmware/jpeg_cold_scan_83/README.md)。

7.0.9交付后用户已报告24MP能跑：总计9781ms、渲染6467、解码934、缓存216、RAW处理3843、拼接1058、编码2091、写卡156。[原读数](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)按当时计时页顺序映射，块数、设备精确身份和原图未确认。不能把该旧反馈当作当前版本的速度、文件或持久验收。

## 保留的24MP处理与7.0.10优化

- mode2从完整RAW请求≤0.5的原厂small-scale图。14204×10652→fp32 0.39847931265830994→5660×4245。一次ROI；长边≥11320才准入，Sensor+拒绝；历史IIQ重新加载未接通。
- 原厂public矩形按6*int(1/scale)-1扩边11，再由原厂矩阵得完整active ROI。consumer完成回写 int(fp32(output/scale)) =14204×10653，与原始10652不同；dequeue和completion分别严格匹配。失败/OOM也可能回写0，精确TID/代次/result property仍拦截到完整consumer结束。
- decoded容量由初始化reader六getter计算，正常Settings+30=0，不新增input-sized fmt13。准入采用 decoded+(outputW+128)*(outputH+128)*20+64MiB；graph border/真实峰值未知，原OOMhook与view实际范围判定保留。
- 复用准确持有的RAW/mono wrapper、包、blob/长度；私有请求清fileloader，producer独立loader仍正常close/unlock。源引用和独立RGB/mono资源保留到完整consumer结束，包括timeout/late。
- 24MP有界NEON RGBA→RGB仅复制每个像素的字节1/2/3，跳过字节0；mono改为有界逐行复制。输入extent、stride、有效区域、输出范围及不重叠检查在写入前完成，尾部不越界。原厂4K像素packer不使用这条优化。
- 24MP无旋转结果在完整consumer fence后交换独立RGB描述符/像素所有权，省去最后一次RGB复制；旋转结果继续有界转换，不进入交换捷径。RAW解码、校准、Black Ref、native processing及质量100不变。
- 原厂有界100MiB编码，worker验证24MP实际长边5660。所有必需JPEG关闭发布后才允许JPEG Only删除本次普通RAW；失败保RAW。XQD/SD路由及Black Ref分类保持。
- 普通24MP另用独立缩小到4K的RGB副本供两张叠加；DE保存固定4K。一轮两张之间不切尺寸。容量仅4K/24MP两桶，错误状态冻结任务mode。

[小倍率原件证据](analysis/firmware/jpeg_24_native_81/README.md)、[当前模块](tools/firmware/jpeg_8k_80/README.md)和[资源生命周期](docs/RESOURCE_LIFECYCLES.md)说明不同边界；7.0.10历史[JPEG原厂检查](docs/verification_7.0.10/NATIVE_JPEG_CHECKS.json)为18连接点/131窗口/16732字节，[packing检查](docs/verification_7.0.10/NATIVE_PACKING_CHECKS.json)69项，[链接确认](docs/verification_7.0.10/PACKING_LINKED.json)记录两处调用及实际NEON；[资源](docs/verification_7.0.10/RESOURCE_CHECKS.json)114项通过。这些历史静态结果保留其版本含义；本版正式测试与源码闭包见[7.0.11验证](docs/verification_7.0.11/README.md)。主机替身未执行原厂RAW processor。

## 配置与4K测量

v1魔数、版本和20字节布局不变。完整校验的旧choice1只读加载为0，不在启动时重写；后续成功setter才以现有原子保存/备份流程写0或2。缺失/读取失败默认4K，陌生记录不覆盖，保存失败不假勾选；扩展尺寸不写成未知原厂enum，native JPEG enum继续1。

JPEG耗时现在13行，新增RGB/mono打包，最近普通4K或24MP结果冻结来源，切菜单不改名，重启清空。4K只观察准确的新拍普通收据和匹配原厂job：请求身份、producer/consumer、完成边界只读跟踪。foreign/replay/不匹配任务不借入测量，不改变4K请求、原厂packer或像素结果。渲染包含解码/缓存/处理/打包，父子耗时不能相加；4K未独立测得的packing不得据零值推断无需打包。

## 下一步设备验收

首先检查色温/色调页面的数字、原厂触屏箭头与短长按，确认编辑只改草稿；吸管只列C1/C2，旧Manual目标不会覆盖手动值。JPEG Only下拒绝进入帧平均/Dual EXP后，短按左上实体键应立即返回。

先按[手动WB验收顺序](docs/features/manual-white-balance.md#安装后的验收顺序)检查两个原WB入口、草稿不自动提交、Apply、K图标、自动/预设/Custom1/2互切、LV、JPEG和新拍RAW的拍摄WB，正常重启确认模式和原厂Custom3保存。相机实际结果未取得；失败保留具体状态，不盲重复写入。

用IIQ16EX、IIQ+JPEG、2400万像素、关闭DE合成保存，新拍一张，实际读卡检查5660×4245及完整图像，读取JPEG状态与13行耗时。重复同条件测量第一张及后续照片，比较7.0.9时先核对条件和实际文件；不能预先承诺提速。失败时保留完整友好状态与RAW，不盲目重试。

还需4K切回与准确新拍计时、四旋转、连续保存、JPEG Only成功/失败保RAW、双卡满卡/移除、回放/重启、Black Ref及正常关机。旧8K配置只读迁移和后续成功保存备份需相机UBIFS验证，主机fixture不替代。

若发生真实原厂OOM，先保存状态与cleanup证据，确认上次请求完整结束，再研究受限替代请求。不能隐藏实际分配失败、抬容量常量或小图冒充成功。

## 历史结果

7.0.6原始8K文件能严格解码，但79.86%黑区，像素地址与旧1600×1200缓存相符。原厂void内存失败/外层成功机制有静态证据，设备该次OOM未捕获。7.0.7改16块和精确OOM保护，用户报告画面正确。7.0.8用户抄录总计43936ms、RAW处理25992ms、16块，设备hash/新文件未独立取得。[原读数](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)

历史8K实现保存在Git历史，旧版冻结验证不改写；它不属于当前普通JPEG生产入口。不同输出尺寸不能作为同尺寸提速比较。早期50%/Sensor+/24MP实验仍撤回，7.0.9重新接通的小倍率路径有独立证据，7.0.10仅优化其像素搬运，7.0.11保持。

## 开发与设备边界

按[发布流程](docs/RELEASE_WORKFLOW.md)做完整开发构建→冻结→默认复建→证据归集，不使用旧对象掩盖源缺失，不覆盖历史验收。原厂SHA、原字节、ABI、校准、RAW与Black Ref要求继续生效。正式主机清单是 tests/current_host_cases.json，目录内额外测试不自动算执行。

本包只替换IQ4 User；XF界面/所有实体快门、独立DE合成图联机发送、历史单独JPG的相机USB枚举、LUT、硬件视频编码、1080p60、视频回放未完成。普通JPEG联机双文件及无卡路径已进入7.0.28测试固件，一次空命名模板4K IIQ+JPEG自动收片已通过，其他组合仍待验收。录像764p/480p H.264 MP4保留。实际JPEG与DE回放/卡失败/关机组合待本版验收；XQD慢Ready原因未知。

相机连接/控制/部署只由唯一执行者串行。对应原件和恢复不明的写入暂停，继续离线工作；正常启动回装不是User不启动时独立恢复证明。无校准/密钥/安全记录授权。Lock Basic原因未查实，用户冷启动保存设置已恢复，不归责用户、不宣称调试绝对无因果，不重新做PIN试验。

公开仓库不含原厂组件、SDK、设备备份、私人照片与绝对个人路径。保留第三方许可。[研究取舍](docs/RESEARCH_HISTORY.md)与[资源生命周期](docs/RESOURCE_LIFECYCLES.md)支持没有聊天历史的agent继续开发。
