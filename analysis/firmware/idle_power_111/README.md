# IQ4 原厂待机发热与可降低功耗的入口

2026-10-16。本次用户明确指出：原厂固件、Original模式也存在开机后待机发热，不能将它归因于扩展Always On。这里只进行原厂二进制、内核配置和当前扩展源码审查，没有访问相机、改变电源寄存器、生成新FPGA或安装省电固件。[用户反馈](DEVICE_REPORT.json)没有可核对的版本、温度、功耗或时钟实测。

## 已确定的区别

屏幕关闭、原厂Working/Idle、CPU空闲和整机系统挂起是不同状态。原厂手册把Display Off Time定义为关闭屏幕，并另提供Auto Power Down；屏幕黑了不代表Linux、DDR和所有电源域已经挂起。[IQ4手册，第64页](https://www.phaseone.com/wp-content/uploads/2022/01/XT_Manual_Book_IQ4_2022_Interactive.pdf)

原厂User有真正的Idle资源退场路径：Working申请PL/GTH资源，Idle按相应所有者释放；PL线程有PMU节点69的电源／恢复管理，不只是改一个状态名称。启用HDMI及特定原厂调试配置存在例外。传感器还有独立的一秒退场定时器。因此“开机即所有成像逻辑持续运行、从不省电”不是现有证据支持的结论；是否在用户相机上进入Idle、请求是否导致物理电源关闭仍需测量。

Boot的[配置及设备树](boot_power_review.md)确定：CPU调频驱动已编入，但仅有userspace策略；描述约1.2GHz、600MHz、400MHz、300MHz四档，均标称同一电压。实际待机频率未知，不能据此说始终全速。CPUidle框架未启用，浅层WFI仍可能存在；系统suspend和PMU接口已编入，也不能据配置声明相机实际会深睡。

## 最有依据的改进路线

1. **先验证原厂Idle是否真正到达。** 记录Working及PL/GTH客户端占用、原厂传感器电源标志和完成状态，对照LCD亮／灭、原版非LV待机及接口状态。若资源确实被遗留客户端持有，按其自身生命周期修复释放；不清其他客户的位，不以屏幕关闭为条件硬切正在保存的硬件。
2. **测CPU频率和工作负载。** 如果低负载时仍保持高频，可研究有界待机降频、拍摄／渲染／LV前恢复性能。当前DT四档并不证明电压会降低；收益不能按频率比例计算。若要增加自动governor或更深CPUidle，涉及Boot/kernel及完整驱动唤醒验证。
3. **减少无意义周期唤醒。** 当前扩展有几处可改为事件等待的后台定时检查，[逐项源码审查](extension_idle.md)已经区分冷启动和使用后停止。它们可能增加CPU活动，但不能解释原厂发热，也没有证据显示功能关闭后仍持续编码或成像。
4. **最后再评估FPGA内部细分时钟门控。** 原厂整体PL资源管理已经存在；额外停止特定成像时钟需要证明它未被AXI/DMA、存储、LV、HDMI等共享，并核恢复顺序。现有输入为编译后的PL配置二进制，不是可直接重综合的原厂HDL工程。AMD平台支持电源域和时钟管理，不代表这块板每个域均可安全独立关闭。[AMD电源管理说明](https://docs.amd.com/r/2024.2-English/ug1137-zynq-ultrascale-mpsoc-swdev/Platform-Management-in-PS)

## 尚缺的实机证据

最小对照应保持环境、媒体和连接一致，比较退出LV后LCD亮／灭的稳态输入功率、原厂温度、CPU频率／忙闲以及PL/GTH状态。确认省电转场后，再测第一张唤醒和RAW／Black Ref、JPEG保存。应记录实际功率变化，不能只凭外壳触感或一个Idle日志推定整个FPGA状态。

本次没有电流／瓦数／降温幅度结果，也没有新的可刷省电版本。当前交付仍是7.1.17。本研究提供可验证的软件入口，未证明用户发热的唯一原因或任何具体节电比例。

## 可复跑记录

- [Boot审查](boot_power_review.md)，`python3 analysis/firmware/idle_power_111/boot_power_probe.py`读取哈希绑定FWR，仅在内存解压原件，保存小型证据。
- [Boot配置与原厂脚本证据](boot_power_evidence.json)及[检查器身份](boot_power_sources.json)。
- [扩展后台审查](extension_idle.md)及[当前源码身份](extension_idle.json)。
- [原厂User电源路径](native_power/REVIEW.md)、[小窗口与输入身份](native_power/NATIVE_POWER.json)由`native_power/inspect_native_power.py`保存；原厂Working合同的较早依据见[旧审查](../low_latency_preparation_96/IQ4_NATIVE_IDLE_POWER_REVIEW_711.md)。
