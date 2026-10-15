# IQ4 7.1.14 离线验证

2026-10-15；P1Linux／IQ 7.01.14，System 9.01.14。

194 对象两次完整源码构建逐对象、User 与 FWP 一致；155 hooks、1538 原厂字节窗口、55 组正式主机和 61 项构建工具检查通过。构建器的对象上限改为 256；对象与总载荷大小、原件、重定位和最终布局约束继续检查。

## 本轮功能与证据

- `NATIVE_SHORTPRESS.json`：重新编译的生产 ARM 适配器与实际原厂入口，验证非零延迟和已缓存关闭值均进入编辑页，不清零；显示 wrapper alias 仅提供身份，未模拟显示。
- `NATIVE_TOOL_UI.json`：原厂 Dual／FA 构造、通知／dirty 刷新及绘制入口，验证显示 3、2、1 秒后恢复原画面文字；OS 队列、字体与画布服务为明确替身。
- `NATIVE_FA_ABORT_RESTORE.json`：原厂 FA 阶段 2→3→0 与原 500ms 设置恢复流程；property／timer 服务为替身，不模拟传感器、RAW 或拍摄完成。
- `CURRENT_HOST_TESTS.json`：55 组正式行为检查，含取消与到期竞争、晚事件、通知异常、重启代次、下一次开始、原厂输出策略和既有功能。
- `LINKED_RUNTIME_PIN_COMPAT.json`／`MANUAL_WB_LINKED_AUDIT.json`：读取最终 User 的三处完整重叠窗口，4384 次字节变异检查，以及独立白平衡入口审查。只接受准确的新 B／BL，错误目标、分支类型、相邻字节和不完整指令均拒绝。

`SOURCE_BUILD.json`、`FINAL_VERIFICATION.json` 与源锁绑定当前产物和测试输入。两份输出来自同一源码根，未证明独立克隆或 Linux 复现。本轮没有连接或安装相机；实际 LCD、触摸／实体按键、取消响应、RAW 保存、关机及启动失败恢复仍需实机验证。
