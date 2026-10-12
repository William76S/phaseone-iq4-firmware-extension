# IQ4 7.0.31：Always On快门防误触

2026-10-13 · P1Linux/IQ **7.00.31** · System **9.00.31**。

Always On仍选中时，技术相机主页与LV的虚拟快门不再发起原厂拍摄请求；原有XT实体按钮的软件转发也受同一限制。按下与抬起分别跟踪，模式切换或漏掉抬起后不会使下一次按键绕过保护。切回Original后恢复正常手动拍摄。

快速从Original重新开启时，先等旧原厂请求清理完成；尚未结束时不接受新启用，菜单不显示成功勾选。完成的旧请求即使处于Original也使用短空队列探测清理，避免旧收尾覆盖新选择。

## 安装后确认

1. 升级后确认P1Linux为7.00.31。ES关闭，Delay Capture应用关闭，退出LV并关闭特殊拍摄模式。
2. 主菜单→相机→待命模式选Always On。先点击主页虚拟快门，确认不会因这次点击启动10秒倒计时，也不会因此报CamIf错误。
3. 如果在LV里检查误触保护，只有菜单当前仍为Always On时应吞掉快门按键。LV与持续机械待命不能同时运行：进入LV可能取消已有待命事务并回到Original；Original下恢复原厂快门行为。
4. 实际同步测试须退出LV、确认Always On仍选中或重新选择，不按后背快门，等待15–20秒后只释放镜头机械快门；保存及准备完成后再拍第二张。读出、Black Ref与重准备期间仍有忙窗口。
5. 切回Original后确认虚拟快门恢复；正常关机重启应默认Original。刚取消就重新开启若未勾选，等原厂清理完成后再选。

## 兼容性与验证

屏蔽位于用户输入入口，未修改通用RemoteCapture setter、机械同步事件、自动准备、RAW像素、Black Ref或热保护。外接机械同步是否实际持续待命仍未验收。独立银色背键的完整分派链未闭合，不声称所有硬键均已覆盖；本次静态确认的是虚拟按钮与XT按钮转发。

Capture One／IQP远程Capture走另一条入口，本轮保持原厂行为。不要将其与Always On混用当成已验证方案；测试机械待命时不从电脑发起拍摄。已有普通关机延期重试依赖事件队列空闲，持续繁忙消息下的重试饥饿只是静态限制，未证明在设备发生，本次没有扩大修改关机调度。

两次完整源码构建各182对象，逐对象/User/FWP一致；119 hooks、1230原件窗口通过。44组正式主机回归（含41项快门边沿用例）及61项工具检查通过。本版未连接或操作相机，实机验收待完成。

7.0.30用户报告：Always On下按后背快门仍进入10秒倒计时，未释放机械快门则CamIf abort并退回Original；LV中同样可触发。用户尚未测试机械快门直接触发。本版针对人为请求入口，不能把屏蔽误触当作机械同步已跑通。

[输入实现与证据](../tools/firmware/f4_shutter_control_64/STANDBY_INPUT_7031.md) · [兼容性审查](../analysis/firmware/low_latency_preparation_96/IQ4_COMPATIBILITY_REVIEW_7031.md) · [其他请求入口](../analysis/firmware/low_latency_preparation_96/IQ4_SOFTWARE_TRIGGER_REVIEW_7031.md) · [验证](verification_7.0.31/README.md) · [安装与恢复](../deploy/iq4_7.0.31/README.md)

FWP SHA-256：`aa041b72107298ce258f445e096aca6aa884d5e5fb99eab53c877375fc0c1721`。
