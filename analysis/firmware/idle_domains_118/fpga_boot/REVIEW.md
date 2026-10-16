# 待机 FPGA 时钟与 Linux 电源域核查

2026-10-17；精确原件离线分析。没有连接相机、读取设备、写时钟／PMU、卸载驱动或修改生产固件。地址均为 Boot 内 ARM64 Image 文件偏移，不能用于其他版本。复现入口为 `probe.py`，逐指令、回调表和 DT 证据为 `EVIDENCE.json`。

## 新发现：四路 FCLK 有常驻软件引用

这是值得进一步测量的候选，并非已经证明的“时钟泄漏”。

1. 两份 DT 都将 `/fclk0`…`/fclk3` 设为 `okay`、兼容 `xlnx,fclk`，分别使用时钟提供者的 ID 71…74。它们没有 `power-domains` 属性。
2. 实际驱动 `fclk_probe`（`0x5d9428`）取得时钟后，无条件依次调用 `clk_prepare`（`0x5d9494`）和 `clk_enable`（`0x5d94c8`）。成功绑定会保留一份时钟引用。
3. 注册的驱动描述符在 `0xd00510`，非零指针只有 probe、remove、名称、OF 匹配表；旧式 suspend/resume 和 device_driver 的 PM 回调字段均为零。没有本驱动的 runtime suspend/resume 接线。唯一 sysfs 属性是 `set_rate`，只做 round_rate/set_rate。
4. 释放引用出现在 `fclk_remove`（`0x5d9310`）：disable 后 unprepare。这是驱动移除路径，不是正常无人操作时的退场路径。
5. Linux 的 `clk_disable_unused_subtree` 在 `0x3711cc` 检查 enable_count；非零就跳过关闭。随后 flags bit 3（IGNORE_UNUSED）也会阻止 unused 清理。因此这四个成功绑定的消费者对 Linux 来说并不“unused”，无需额外 `clk_ignore_unused` 才会保留。

所以，**若驱动在相机上成功绑定，四路 FCLK 的 Linux 引用会跨越普通应用空闲持续存在**。但 Linux 引用不是 PL 电源轨读数，也不能证明每路时钟实际仍传播到 FPGA 内部逻辑。PMU、PL 内部门控或外部电源都可能另行使其无效。尚未确认这四路分别供哪些实时消费者；共享 AXI／控制链可能需要其中某路一直可用。

完整 ext2 的 2,156 个普通文件中，相关固定字符串只命中 `modules.builtin` 的驱动记录，没有找到原厂文件对 `/fclk` 或 `pm_clock_disable/enable` 的常规控制者；原厂 User 也未命中所查固定字串。此项不能排除动态路径、直接 MMIO、PMU 私有逻辑、持久 autostart 或运行时追加内容。

## `critical` 与 `ignore-unused` 不是从 DT 标签猜出的

时钟提供者实际在 `zynqmp_clock_probe`（`0x379248`）通过 EEMI `query_data` 查询拓扑，query ID 2 的回复在 `0x3794bc` 提取通用 flags。`zynqmp_clk_register_gate` 从拓扑记录读取 flags 并交给 common clock 框架（`0x378494`、`0x3784cc`）。因此不能仅凭 `/fclk0` 名称宣布它有无 critical 标记。

common clock 的精确代码有两条独立保留条件：unused 清理跳过 bit 3；注册时 bit 11（CRITICAL）进入额外 prepare/enable 路径（`0x37301c`、`0x373160..0x373180`）。当前没有读取这台相机的实际拓扑回复、clock flags 或 enable_count，也不把静态 bootargs 中未见 `clk_ignore_unused` 当成当前 cmdline 的证明。即使没有这两个特殊标记，FCLK 驱动持有引用本身已经足以保留时钟。

## PMU release 与真正断电需要分开

- 实际 Linux `zynqmp_pm_release_node` 发 API `0x0e`；`force_powerdown` 是另一个 API `8`，`set_requirement` 是 API `0x0f`。release 不是强制关电函数的别名。
- generic power domain 驱动 attach 时 request_node，power_on/off 时 set_requirement，detach 时才 release_node。power_off 还检查 wakeup 路径，必要时保留 wakeup 能力。这是一套真实实现，不是仅有接口名。
- EEMI 回调表已经与上述实际函数地址逐项核对。SMC 调用会返回和转换错误，不是无条件成功：精确实现映射状态 0→0、2002→-13、2004→0、2005→-125、2008→-87、19→-524，其余→-22。这里不把每个数值自行解释成物理电源结果。
- 两份 DT 未找到 node 69 的 generic-domain 消费者；PL top-level、video PHY 也没有 `power-domains`。该系统的 PL node 69 请求／释放主要应按已有 User 原厂链路审查，不能凭 generic-domain support=y 认为普通应用空闲已自动关闭全部 PL。
- `zynqmp_pm_get_node_status`（`0x5ba1b0`）确有 API 3 查询与三项返回数据写出；`zynqmp_clk_gate_is_enabled` 确实经 EEMI `clock_getstate` 查询硬件侧。它们是后续状态观测方向，此次没有执行。

AMD 对 ReleaseNode 的说明也是放弃调用处理单元对资源的使用，使资源**可能**进入不活动状态，而非承诺资源必然已关断；可作语义背景，不能替代本相机 PMU 版本的实现证明：[AMD XilPM 文档](https://docs.amd.com/api/khub/documents/z01Pg7~WTCVHiCGqKJGWsA/content)。Linux 调试接口也将 release 和 force power down 分列：[AMD ZynqMP Linux PM](https://xilinx-wiki.atlassian.net/wiki/spaces/A/pages/18842232/Zynq%2BUltraScale%2BMPSoC%2BPower%2BManagement%2B-%2BLinux%2BKernel)。

本轮根任务进一步发现 User 的 PL off 发布会忽略 PMU release 返回值，且 debug skip 也可报告 off。因此之前 DVFS 接受到 Working/PL/GTH 软件状态为零，只能支持软件资源条件成立，不能补成 PL 物理断电测量。具体 User 指令证据由同级调查保存。

## 不影响拍摄的下一步边界

优先做观测，而不是直接关闭这些共享时钟：

- 同步取普通空闲前后 Working/PL/GTH 的请求、实际状态和所有者，原厂 PL release 的结果、access drain 是否成功、debug skip、HDMI／网络需求。
- 读取已经存在且可读的 `clk_summary`、相关 per-clock flags/count、驱动绑定和 PM runtime 状态；不为了读取而临时挂载／写入，不把缺失节点当作时钟已关。
- 若已有安全只读后端，核 PMU node 69 的状态／使用者及原厂 power-good。不要把向调试接口写一个“查询命令”误当普通文件读取；需要单独确认接口和调用生命周期。
- 若确认某路确实空闲且仍有可消除的 FCLK 引用，必须先查所有消费者、DMA／AXI drain 和原厂复电顺序，再在同一资源所有权下实现配对 enable/disable。频率修改不能代替门控，驱动 unbind 也不是生产优化方案。
- RAW 压缩、Black Ref、Frame Averaging、Dual EXP、LV、JPEG、卡保存及联机期间不能门控其共享时钟。拍摄前需先同步复原时钟／电源，完成原厂 readiness 检查后再继续；失败保留原厂工作流程，不伪造 ready。应用显示熄屏或低 CPU 负载均不足以授权 PL 断电。

没有测出节省的瓦数、温度或唤醒延迟，不能排序 CPU、传感器、FPGA 的实际发热占比。本轮找到的是具体可查的常驻时钟引用和状态可信度缺口；没有改变 RAW 或黑参考。

## 复现

在仓库根目录运行：

```sh
build/native-audit-env/bin/python analysis/firmware/idle_domains_118/fpga_boot/probe.py
```

输入为本地许可范围内的原厂 FWR/User；脚本固定校验 FWR、Boot、Image、User SHA，校验 Boot 分区表和 rootfs uImage CRC。只在内存解包，输出选择的符号窗口、26条指令断言、完整 FCLK 驱动非零字段、EEMI 回调、两份 DT 和固定字串调查，不输出新的原厂镜像。它复用 CPU-frequency 调查的 kallsyms 解析器和 `inspect_boot.py`，依赖哈希也记录于结果。
