# 当前状态

**2026-10-13 · 7.0.31测试版**，P1Linux/IQ **7.00.31**，System **9.00.31**。

Always On仍选中时，技术相机主页与LV的虚拟快门不再发起原厂拍摄请求；原有XT实体按钮的软件转发也受同一限制。按下与抬起分别跟踪，模式切换或漏掉抬起后不会使下一次按键绕过保护。切回Original后恢复正常手动拍摄。

快速从Original重新开启时，先等旧原厂请求清理完成；尚未结束时不接受新启用，菜单不显示成功勾选。完成的旧请求即使处于Original也使用短空队列探测清理，避免旧收尾覆盖新选择。

| 层级 | 结果 |
| --- | --- |
| 静态 | 119 hooks、1230原件窗口；既有按键入口增加模式判断，机械同步与自身RemoteCapture不经此入口。 |
| 主机 | 44组正式用例、61项工具检查通过；含41个快门边沿组合、取消后再启用、录像交互及既有关机/Black Ref分类回归。 |
| 构建 | 两次完整源码构建各182对象，逐对象/User/FWP一致。 |
| 安装物 | [IQ4_7.0.31.fwp](deploy/iq4_7.0.31/IQ4_7.0.31.fwp)，14644059字节；SHA `aa041b72107298ce258f445e096aca6aa884d5e5fb99eab53c877375fc0c1721`。 |
| 设备 | 7.0.30主页和LV快门误触失败反馈；直接机械触发未测。本版未连接、安装或实测。 |

下一步先按[测试步骤](docs/RELEASE_7.0.31.md)确认Always On仍选中时虚拟快门不再开始10秒等待。持续机械同步必须退出LV；等待15–20秒再直接释放机械快门。IQP电脑拍摄、银色背键完整分派与持续待命兼容性未验收。保留Delay Capture编辑器、RAW/Black Ref及其他既有功能。

## LV 与机械待命并行调查（2026-10-13）

离线确认：IQ3 Zero Latency进入LV时也撤销准备；IQ4从LV拍摄先停预览、复位capture FSM，再进入拍摄计划。另找到MultiConn外部输入经ExternalTriggerMux到RemoteCapture的原厂路由，但用户PC同步线的具体电气映射、LV下提前准备及当前曝光是否能完整接收仍未证明。不能仅删除LV门控。详见[调查与下一步证据要求](analysis/firmware/low_latency_preparation_96/LV_STANDBY_FEASIBILITY.md)。本轮没有相机访问、生产修改或新安装物；7.0.31仍要求退出LV后待命。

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

**待命模式7.0.30用户误按仍超时；7.0.31防误触待实机。** 主菜单→相机→待命模式提供Original／原版与Always On／总是待命，每次开机回到原版。仅非XF、ES/LV/帧平均/Dual EXP关闭的普通外接机械快门同步准入；真实RAW入队、原厂Done和恢复空闲后再次准备。读出、所需Black Ref和重准备仍有忙窗口，不保证此时触发接收，未证明等同IQ3零延迟。首张、连续触发、取消、热量和耗电仍待测试。[原版本证据](docs/verification_7.0.27/README.md)

保留7.0.26的4K/24MP两张叠加合成及7.0.25的Dual EXP长帧修正。

已完成 [XFSystem 8.03.3 离线组件比较](analysis/firmware/baseline_803_95/README.md)：IQ4 的 19 个组件中仅 User 变化，其他 18 个及整个 XF FWR 与 8.02.0 字节相同；XShutter Code 从 1.01.6 更新为 1.02.1。新 User 为 6.04.4，动态依赖一致，但旧 1045 个地址窗口仅 42 个相同。当前扩展是完整 User 替换，覆盖安装会丢失新版 User 改动，混合 XShutter／配置组合未验收。该调查没有移植或访问相机，生产基线仍为 8.02.0。

[版本说明](docs/RELEASE_7.0.28.md) · [验证](docs/verification_7.0.28/README.md) · [安装与恢复](deploy/iq4_7.0.28/README.md)
