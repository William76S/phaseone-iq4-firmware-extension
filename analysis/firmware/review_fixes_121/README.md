# 四项审查缺陷的修复依据

版本 7.5.4，2026-10-18。审查基线为 `bd3f7a0`／7.5.3，发现与原始复现见[审查记录](../../../docs/reviews/2026-10-18.md)。原厂 User SHA-256 为 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。

## JPEG 卡资源与成功收据

原厂 `0x8ca888` 在 `0x8ca980–0x8ca99c` 先登记 client 再等待；`0x8cafbc` 超时返回 1 不撤销该位。`publish_card()` 现在在调用前记录已证实空闲且仅由当前 JPEG worker 使用的镜像 client，成功、非零返回及异常均经过对应释放。只有申请成功才进入写卡，最后恢复主卡路由；无法证明释放则停止扩展后续工作。没有直接写掩码清除他人占用。

原厂 JPEG 成功尾部 `0x8e1bc8–0x8e1bdc` 为下一张保留来源及输出 client。单 worker 返回成功后，扩展按已核对的 task、原厂对象／client 名称、主卡／来源字段释放自己的两个 client，再完成原有发布收据。原收据的目标掩码、文件身份、普通拍摄分类、JPEG Only 图库确认和失败保 RAW 条件均保留。清理失败不伪造成功，不将失去身份的 RAW 留给之后盲删。

正式 `jpeg_worker_replay` 用例现在模拟原厂只释放自己 client 的行为，并新增镜像超时、申请异常、释放失败、成功队列保留、Only／Both、单 SD、24MP、外部 client 保留和下一张继续保存。两项关键用例分别对旧提交源码进行负向对照，旧实现失败、现实现通过。既有收据模块另行验证准确删除、失败保 RAW 和 Black Ref 排除；运行时集成用例不等于在真实卡上执行删除。

## 17:6 辅助线

模式 8 不再被 `grid.inc` 中两处 `<=7` 排除，改用共享模式数量。回归实际调用布局和绘制分发，要求正常 640×480 取景在 17:6 时使用 `80,127 640×225` 的构图范围，不只检验几何函数。

## 一秒延时

原厂初始路径 `0x8f7dfc` 的 `CMP W0,#1000` 配合 `0x8f7e00` 的 `B.LS`，把 1000 ms 当成立即拍摄。新增准确 B hook 到 `iq4_delay_threshold_wrapper_121`，只执行 `CMP W0,#999` 并回到原 `B.LS`。所有通用寄存器、栈、LR 保留，仅产生比较所需 NZCV。后续原定时器、每秒递减、拍摄提交和 10 ms 显示恢复哨兵不改。

原一秒 Timer.Start 包装接受 1000–30000 ms 的准确配置，形成相同取消票据。立即拍摄墓碑的范围相应变为 `<1000`；一秒配置不再被错误标记为已直接提交。帧平均首帧取消继续通知原厂 Abort。共享原字节检查只接受本次准确 B 目标与既有 BL 目标，其他字节／分支类型／目标变化仍拒绝。

复核实际交付二进制：

```sh
python3 tools/firmware/delay_capture_98/check_threshold_121.py \
  --user build/repro7.5.4/linked/P1Linux_RatioMask_JPEG_7.05.4.bin \
  --link-report build/repro7.5.4/linked/LINK_REPORT.json \
  --output build/check-threshold-7.5.4.json
```

`test_cancel_wrappers.py` 在 AArch64 主机模拟器中验证 0、999、1000、2000、30000 等边界和原桥接的寄存器／帧保护。`test_cancel.cpp` 验证一秒正常到期、取消、旧事件、新一轮及帧平均 Abort。模拟器的相机、传感器与原厂服务并未真实运行，不据此声称硬件验收。
