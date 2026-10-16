# IQ4 待机传感器、FPGA 与时钟核查

2026-10-17。基于精确原厂 User／Boot 二进制及当前 7.1.23 扩展源码的离线调查。本轮没有连接相机、改生产代码、重新打包、刷写或修改设备电源。当前交付仍为 7.1.23。

## 结论

原厂已有传感器关闭／睡眠及 FPGA 资源释放逻辑，不能把待机发热简单解释为这些模块一直全速工作。本轮定位到四路 FCLK 的常驻软件引用、原厂关电状态的可信度缺口，以及几处扩展闲置轮询。它们是具体的后续测量／优化对象；尚未证明哪路物理时钟本应关闭而未关，也未测得功耗和降温收益。

| 对象 | 原件／源码中实际存在的行为 | 结论的边界 |
| --- | --- | --- |
| 传感器 | 普通拍摄清理有立即或延迟约 1000 ms 的关闭分支；先复位输入与参考时钟，再提交独立电源控制请求。IMX211／461／411 也有实际睡眠和唤醒寄存器序列。 | LV 续接意图可保留准备状态；传感器标志独立于 PL。尚未找到普通空闲漏调用关闭的证据，软件标志不是电源轨测量。 |
| FPGA（PL）与高速收发器（GTH） | Idle 按资源所有者释放 GTH，再释放 PL；唤醒有电源就绪、寄存器恢复、版本检查和禁止访问解除。HDMI overlay／LV 需求可以让 GTH 继续保持。 | 正常显示熄屏不等于所有资源空闲。其它持有者、HDMI、网络及私有 PMU 行为必须分别核查。 |
| 通向 FPGA 的四路 FCLK | 两份 DT 启用 fclk0…3。实际驱动绑定成功就 prepare／enable，只有 remove 释放，没有普通休眠／runtime PM 回调。非零引用使 Linux 的 unused 清理跳过它们。 | **已找到常驻引用，未证明错误常开。** 是否实际传播到 PL、哪些是共享 AXI／控制所必需、独立电源关闭后是否仍有功耗，尚待设备状态。 |
| 原厂 PL “已关闭”状态 | access drain 失败会保留状态；但调用 PMU release 后未检查返回值，就发布 actual=false。debug skip 分支也可直接发布 false。 | 软件 off 不能充当物理断电证明；也没有证据说用户设备 release 实际失败。release 本身是资源使用权释放，不等同强制断电。 |
| 网络 | UseEthernet 构造默认 true；该协调路径按设置独立于 Working／Idle 保持请求。 | 运行时设置、物理链路／电源和是否无用仍未知，不能据此宣布以太网一直耗某个瓦数。 |
| 扩展后台 | 旋律首次使用后空闲 20 ms 检查；录像模式首次打开后闲置 worker 100 ms 检查；Original／XF 机械接口 500 ms、空 JPEG worker 600 ms 检查；调频每秒读取完整诊断样本。 | 是可减少的唤醒机会，不是测得 CPU 占用。未发现正常成功完成的 JPEG／录像／DE 仍持续编码或可证明的资源泄漏；失败／晚结果保留所有权不能强清。 |

此前 7.1.22 的“空闲频率生效、533/533/533 MHz”支持当时软件 Working／PL／GTH 准入成立。结合以上状态发布和独立传感器标志，它仍不能证明物理传感器、PL 电源轨及内部时钟已经关闭。7.1.23 多档策略尚无本轮设备验收。

## 如何继续降低功耗而保留拍摄

1. **优先让真正闲置的扩展线程等待事件。** 旋律／录像的无任务阶段、调频采样可以先优化；模式、启动、停止和关机必须可靠唤醒。JPEG 冷扫描和 Original／XF 的等待改动需要补齐通知，不能删轮询后重新造成重启 JPEG 不出现或待命无法接管。
2. **补足原厂状态观测。** 同时记录传感器准备／关闭过渡、Working／PL／GTH 所有者、PL drain 与 release 结果、HDMI／网络需求。优先读取已有 clock summary／绑定／PM 状态；不存在就报告不可用。PMU 查询接口有实际实现，但需要验证调用和生命周期后才能接入，不能把写调试文件的“查询命令”当普通文件读取。
3. **再决定四路 FCLK 是否可门控。** 先证明当前实际启用、用途和所有消费者已退出，再在原厂资源生命周期内成对关闭／恢复。直接改 DT 频率或卸载驱动不能代替这个过程。若有必要修改 Boot，不能通过仅 User 更新包假称已改内核驱动。

所有后续门控必须在拍摄准备、RAW／DMA／Black Ref、Dual EXP／帧平均、LV、JPEG／DE、卡保存／联机等真实消费者退出之后发生；工作前先恢复并通过原厂 readiness，不能伪造 ready 或只看 CPU 空闲。晚到渲染与不确定释放继续保留资源，错误恢复和热保护不变。屏幕熄灭、应用空闲、Linux 挂起是不同状态。

当前还不能承诺“关掉某四路就降温多少”，也不能给 CPU、传感器、FPGA 的发热占比排序。这轮完成的是能定位到实际指令和驱动表的调查，不是新的省电固件或设备验收。

## 证据与复现

- [原厂 User 电源协调和状态发布](control/EVIDENCE.json)：26 条精确指令、4 个有界窗口，含 HDMI／Ethernet 和 PL release。
- [传感器调用与控制时序](sensor/SENSOR_IDLE.json)：on/off、延迟关闭、sleep vtable、独立状态和参考时钟 reset。
- [Boot／四路 FCLK 和 PMU](fpga_boot/REVIEW.md)：25 个函数窗口、26 条指令、完整 FCLK 驱动描述符／唯一属性、EEMI 回调及两份 DT；扫描 2,156 个 rootfs 普通文件的固定字串结果也保留了未发现的边界。
- [扩展所有权与闲置任务](owners/REVIEW.md)：20 个当前源码身份、7 个等待／控制锚点，与生产 recipes 绑定。
- [本轮验证与交付身份](VALIDATION.json)。

原厂 User 为 `P1Linux_6.03.21.bin`，11,874,544 字节，SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。Boot `4.00.13` SHA-256 `7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e`；该 Boot 在此前检查的 8.02／8.03.3 原件中相同，不能据此推导任意其它固件兼容。脚本只读取本地合法原件并输出有限分析，不发布镜像。

在仓库根目录，以 Python 3.12+ 和 Capstone 运行：

```sh
build/native-audit-env/bin/python analysis/firmware/idle_domains_118/control/inspect_control.py
build/native-audit-env/bin/python analysis/firmware/idle_domains_118/sensor/inspect_sensor_idle.py
build/native-audit-env/bin/python analysis/firmware/idle_domains_118/fpga_boot/probe.py
python3 analysis/firmware/idle_domains_118/owners/check_sources.py
```

这些是原件、调用与源码核查，不能代替相机测量。分析只适用所绑定版本和当前来源哈希。
