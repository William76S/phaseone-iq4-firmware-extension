# IQ4 7.0.27：外部机械快门持续待命测试

2026-10-12 · P1Linux/IQ **7.00.27** · System **9.00.27**。

主菜单→相机新增**待命模式 / Standby Mode**，可选**原版 / Original**或**总是待命 / Always On**。每次开机回到原版。总是待命用于关闭电子快门、通过同步线使用第三方机械快门的普通技术相机拍摄；一次开启后由后背准备，并在真实拍摄完成后重新准备。

使用原厂拍摄入口、触发设置、读出、Black Ref和保存流程。延长的是已确认普通采集的等待，不是所有系统超时。未触发时选原版会结束本次准备；同步已到则先完成照片。原厂队列拒绝或取消不能触发下一轮。存储格式仍按现有IIQ/JPEG策略。

LV、电子快门、XF、帧平均、原厂Dual EXP、工具/生产采集和未知原厂计划不进入持续等待。读出、Black Ref、保存背压及再次准备期间仍有忙窗口；机械快门在忙窗口触发可能不被接收。**本版尚未相机验收，不承诺与IQ3零延迟具有相同时序。**

普通关机先取消准备，等待原厂拍摄回调退出后继续；延期期间manager仍处理原厂事件。热保护、原厂直接进程退出没有被延迟。没有修改温度阈值、安全码、校准、RAW像素或压缩算法。

两次完整源码构建各176对象、114 hooks，逐对象、User、FWP一致。新增待命菜单、生命周期和原指令检查；完整主机结果见[验证记录](verification_7.0.27/README.md)。保留7.0.26的DE合成4K/24MP及7.0.25的Dual EXP长帧修正。仍基于8.02.0原件，未移植8.03.3。

[安装、禁用与恢复](../deploy/iq4_7.0.27/README.md) · [实现与原厂接口](../tools/firmware/low_latency_preparation_96/README.md)

## English

Camera → Standby Mode adds Original and Always On, defaulting to Original at every boot. The test mode prepares a native ordinary technical-camera capture with electronic shutter and Live View off, waits for actual mechanical sync, then rearms only after positive ordinary RAW queue admission, native Done and a drained idle interface. Native readout, Black Ref, storage and thermal protection remain. Readout/processing/rearm have busy intervals. This release has source-build and host evidence, but no camera acceptance or guarantee of IQ3 Zero Latency electrical equivalence. Choose Original to cancel untriggered preparation; an already-triggered photo completes through the factory path.
