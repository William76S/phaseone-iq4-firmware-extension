# IQ4 7.6.1 · 修复录像准备与JPEG联机复用

2026-10-25。P1Linux/IQ **7.06.1**，System **9.06.1**。

- 修复开启录像或切换尺寸后可能一直“准备中”、按快门不能录制的问题。需要状态推进时继续检查；真正关闭且无待办时仍进入空闲等待。
- 修复7.6的JPEG联机复用未生效问题。支持真实拍摄入队的零路由位，匹配同张照片后使用卡端JPEG副本；不同照片/处理参数不混用，卡与电脑的成功确认仍独立。
- 保留7.6的JPEG读取、LUT与叠加显示优化，以及原有RAW、Black Ref、长曝光、FA、Dual EXP和调频保护。

只改变三个编译模块，其余207个保持。新增录像控制器与会话联合测试、真实零mask联机回归；修复前失败、修复后通过，相关内存/未定义行为检查通过。完整验证与哈希见[验证记录](verification_7.6.1/README.md)，[技术说明](../analysis/firmware/review_fixes_148/README.md)。

本版未刷写或操作相机。请优先确认录像开关/尺寸切换后可开始、停止、再次录制，以及R+J联机正常收片。沿用既有FWP安装方式；本包只更新Linux User应用。

## English

Fixes two7.6 regressions: idle video sessions now retain controller progress while video mode or a resolution transaction is active, and explicit transitions wake sleeping workers. JPEG sharing now accepts the unresolved route masks used by actual capture admission, while retaining exact photo/render-state matching and independent destination receipts. New connected tests fail on the previous implementation and pass on this fix. Hardware acceptance is pending.
