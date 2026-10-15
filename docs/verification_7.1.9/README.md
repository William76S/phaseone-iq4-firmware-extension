# 7.1.9 验证记录

日期：2026-10-15。静态、隔离原厂指令模拟、主机与源码构建；本轮未连接或操作相机。

| 层级 | 结果 |
| --- | --- |
| 静态／链接 | 140处hooks、1439原件窗口通过；沿用精确格式化调用点，不新增采集或计时hook。 |
| 原厂指令 | 旧7.1.8与本版适配器各8组原厂构造／状态／计时病例；100／170像素按钮各一组收据后新旧对照。两种VirtualReady普通计划路径均显示DoneFlushing等待返回后，CaptureExposing仍为1并进入DoneIntegration等待。 |
| 主机 | 51组正式用例与61工具检查通过。显示谓词覆盖严格owner／代次／普通body、收据后状态、Off、取消与维护；LongExposing、Black Ref、Delay及非自有显示保留。 |
| 构建 | 两个新输出目录各重编译190对象，逐对象／User／FWP一致。macOS arm64、同一源码根；不代表独立克隆或Linux／设备验收。 |
| 安装物 | IQ4_7.1.9.fwp，14,771,724字节，SHA `cc4632fbf9d09072ad17f3a4b12cf89a77b308408eebe37b46fa74d950f17d99`。 |
| 设备 | 本版未测试。7.1.8用户报告Always On仍显示变化的秒数及快门图标；该现场的唯一原因没有证实。新包显示、单次机械触发、Original恢复、Black Ref与关机待验证。 |

[原件证据](../../analysis/firmware/standby_animation_102/README.md)与NATIVE_EVIDENCE_718／NATIVE_EVIDENCE_102记录准确输入、旧／新对象和明确服务替身；计时模拟执行原厂构造及事件，但所有权、OS与传感器服务不是真实设备。收据后对照的谓词也是服务替身，运行时生命周期由单独主机用例覆盖。DoneFlushing是软件等待收据，不据此推断机械快门电气边沿或真实延迟。

SOURCE_LOCK、INPUTS、COMPILE、BUILD_CONTEXT与SOURCE_BUILD绑定本版输入源码、对象和双构建身份；CURRENT_HOST_TESTS绑定登记源及测试，不等于完整主机预处理闭包或物理RAW算法执行。静态快门图标和原厂timer保留；仅隐藏自有普通body中CaptureExposing的文字，包括初段实际曝光秒数。

保留7.1.8竖拍透视、7.1.7卡维护及7.1.6旋律线程修复；它们的设备验收不能由本次显示测试或全套主机通过代替。

[安装与试测](../RELEASE_7.1.9.md) · [待命模块](../../tools/firmware/low_latency_preparation_96/README.md) · [当前能力](../../evidence/CAPABILITIES.json)
