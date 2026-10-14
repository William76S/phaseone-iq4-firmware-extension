# 当前状态

**2026-10-14 · 7.1待命实测失败，尚未交付下一版修复。** 用户确认首次外部机械触发仍先进入10秒流程，第二次触发才出片；随后可单次触发，但空闲约一分钟后再次需要两次触发。期间Always On始终选中。冷启动首拍和持续待命均未通过，不能把前几次触发后的可用状态记作成功。

本轮只读核对最终7.1 User及原厂路径：待命入口已正确链接，97个待命运行时指令窗口与最终User一致。存在独立于屏幕的Working/Idle电源管理；已找到的60秒定时器属于日志写卡，不能据此修改拍摄超时。还发现原厂准备取消和MultiUnit转交可能未产生现有拒绝收据，但尚不知道设备是否走到这些分支。下一步需要现有7.1“同步诊断”的拍摄阶段、准入、请求／准备、RAW／完成，以区分未准入、请求滞留与未重新准备；不应仅凭时间盲目重复拍摄请求。[最新反馈与调查边界](analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_71.json) · [原厂电源生命周期](analysis/firmware/low_latency_preparation_96/IQ4_NATIVE_IDLE_POWER_REVIEW_711.md)。没有改动生产代码、刷写或新增设备测试。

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
