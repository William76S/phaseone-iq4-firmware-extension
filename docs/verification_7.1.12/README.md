# 7.1.12 验证记录

日期：2026-10-15。本轮未连接或操作相机。

| 层级 | 结果 |
| --- | --- |
| 原厂执行 | 短按与长按的真实快捷分支证明绕过leaf activate；独立数字绘制显示17s而不经过旧elapsed hook。计时、直接拍摄、Stop和桥接指令离线执行，OS/服务为替身。 |
| 主机 | 53组正式检查、61工具检查通过；两设置入口／Apply／关闭，两个秒数源，取消到期竞争、并发输入、迟到通知、重新拍摄、取消后Off／1秒、错误和释放成对处理。共享待命原件窗口接受准确两个Delay BL，340个其他字节变化拒绝。 |
| 构建 | 两个新输出目录各编译192对象，逐对象／User／FWP一致。146 hooks、1471原件窗口、loader、异常展开及包检查通过。同一macOS arm64源码根，不代表独立克隆或Linux验证。 |
| 安装物 | IQ4_7.1.12.fwp，14,847,179字节，SHA `584c5761c1657f8a6411bfc4e10e1dde1ed77fe0ea070237e29c7806038c63e5`。 |
| 设备 | 本版未验收。实际UI事件、机械同步、取消响应、保存及关机待确认。 |

原厂证据：[快捷入口](../../analysis/firmware/delay_shortcut_105/NATIVE_EXECUTION.json)、[秒数绘制](../../analysis/firmware/standby_timer_105/DRAW_EVIDENCE.json)、[延迟与停止](../../analysis/firmware/delay_cancel_105/NATIVE_CHECK.json)。

显示策略只读取扩展原子状态并检查实际控件；后段长曝光、Black Ref、真正延迟及Original仍走原显示。取消只在尚未提交曝光的准确延迟计时owner生效；新旧计时通知用取消记录和原厂Ready区分，不强清传感器或其他任务。源、对象和检查身份由本目录SOURCE_LOCK／SOURCE_BUILD／COMPILE／CURRENT_HOST_TESTS绑定；它们不能替代设备OS和电气时序。

[安装与试测](../RELEASE_7.1.12.md)
