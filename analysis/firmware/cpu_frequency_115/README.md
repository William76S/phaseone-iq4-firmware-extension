# IQ4 CPU 自动调频：接口、执行驱动与策略的区别

2026-10-17，离线原件审查；没有连接设备、设置频率或修改固件。此记录不改变当前 7.1.20 交付身份。

**结论：原厂有真正执行 CPU 频率切换的驱动，但没有编入标准的按负载自动调频策略；在随包 Linux 启动链及两个原厂应用中，也未找到常规的用户态 CPU 自动调频控制者。** 因此不能把“支持 CPUFreq”说成“已实现按负载自动升降频”。尚不能据此证明机器永远固定在最高频率，或排除私有固件／设备持久脚本中的策略。

## 从实际二进制确认的链路

所有地址均是这个精确 Boot 内 ARM64 Image 的文件内偏移，CPUFreq 表中的指针按该 Image 的虚拟地址基准校验。不是其他版本源码地址。

| 层次 | 原件中的证据 | 能说明什么 |
| --- | --- | --- |
| 配置 | config 第442–461行：`CPU_FREQ=y`、`CPUFREQ_DT=y`，默认及唯一 governor 为 `USERSPACE`；ondemand、conservative、schedutil 均为 `not set` | 自动 governor 不是被运行时关闭，而是没有编入这份内核，也不是可加载模块 |
| 注册 | 重建并核对 34,114 个 kallsyms；对 governor 注册函数只找到 `cpufreq_gov_userspace_init` 在 `0xc20d94` 的直接调用 | 实际 Image 中存在 userspace 注册代码，和配置相符 |
| 策略启动 | `cpufreq_userspace_policy_start`（`0x595118`）只记录启用状态／当前频率并加解锁；无周期工作、负载采样或间接调用 | 启动 userspace 本身不会自动跟随负载调频 |
| 手动请求 | governor 回调表 `0xcfbee8` 的 setspeed 指向 `cpufreq_set`（`0x594e50`），后者调用 `__cpufreq_driver_target` | 设置请求有真实执行入口 |
| CPU 驱动 | `cpufreq-dt` 表的 target_index 指向 `set_target`（`0x595260`）；`0x59529c` 调用 `dev_pm_opp_set_rate` | 不是仅创建几个 sysfs 文件的空壳 |
| 时钟执行 | `dev_pm_opp_set_rate` 包含多处 `clk_set_rate`；ZynqMP divider 回调经实际 eemi_ops 表槽 `0x8abc50` 指向 `zynqmp_pm_clock_setdivider`，最终发 PM API `0x27` | 平台调频后端已编入；仍需设备确认绑定与成功切换 |
| 可选档位 | 两份 DT 都含约 1.2GHz／600MHz／400MHz／300MHz 的 CPU OPP；旧记录另确认其电压均为1.0V | 这是声明的档位，不是运行频率测量，也不代表同步降压 |

直接分支扫描未找到 `cpufreq_add_update_util_hook` 的调用者；它是补充证据，不代替配置与实际 governor 回调的核查。userspace 的 limits 回调可以在上下限改变时调整频率，这与持续按负载调频不同。

Linux 4.19 [官方说明](https://www.kernel.org/doc/html/v4.19/admin-guide/pm/cpufreq.html#userspace)也明确：userspace 将频率选择交给用户态。这里的结论以 IQ4 实际配置、指令和回调表为依据，文档只用于解释语义。

## 是否由原厂应用接管

- ext2 的3,047个目录项中，扫描了全部2,156个普通文件，含330个ELF、30个 `.ko`；没有发现标准调频控制脚本或 governor 模块。token 命中仅为 builtin 模块目录，以及 libc／ldconfig 中通用的 CPU sysfs 路径，不能当作调频守护进程。
- 确认 BusyBox init → `p1-rcS`／`rcS`，以及 `boot_run_p1linux.sh` → User／Factory 应用启动链；同包脚本没有常规 CPU 调频写入。
- 独立列出 Boot 的 SquashFS：只有三种字体、三个软链接和校验文本，不含另一个调频守护进程。
- 精确扫描原厂 P1Linux6.03.21 与6.04.4：未命中 `cpufreq`、`scaling_setspeed`、`scaling_governor`、频率上下限、CPU sysfs 路径或 PM clock setrate／setdivider 命令。字串缺失只是有界否定，不能排除动态拼接路径或直接寄存器操作。
- 两版均有 `ReInitializeAfterClockChange not implemented!` 字串。旧版 `0x872730` 的对应回调只有一次诊断调用后返回，虚表项在 `0xda7b50`；它是 IQP 开发接口的空实现。**这个回调的实际重初始化操作未实现，但“clock”具体指什么尚未确认，不能据此推出 CPU 调频驱动或整个电源管理未完成。**
- 既有[原厂电源管理审查](../idle_power_111/native_power/REVIEW.md)已定位 PL／GTH 的请求与释放和传感器延迟退场。这些是电源域管理，不能替代 CPU 按负载选择频率的策略。

独立重新读取官方 XFSystem8.03.3 包，确认其 Boot4.00.13 与旧输入 SHA-256 相同，所以此处内核、rootfs、DT 结论也适用于该包提供的 Boot。新应用的本次检查仅包括上述 token 与未实现提示字串，不把旧版回调地址套用到新版。

## 仍不能由离线文件确定的事情

没有读到当前相机的 `scaling_driver`、`scaling_governor`、实际频率、频率驻留时间、功耗或 SoC 温度；也没有完整审计 PMU／R5 所有私有逻辑。启动链允许持久存储中的 `autostart.sh`／`late-autostart.sh`，设备上的这些文件未读取。实际 DT 选择、驱动 probe 是否成功也需要运行状态确认。

`CONFIG_CPU_IDLE=n` 不能解释成 CPU 一直忙转：精确指令确认 `default_idle_call` → `arch_cpu_idle` → `cpu_do_idle`，后者确有 `DSB; WFI; RET`。内核存在默认空闲等待中断的路径，但这里没有测量各 CPU 实际停留的时间。

整机休眠另有实际入口：`zynqmp_pm_init_suspend_work_fn`（`0x385ef0`）和 `zynqmp_pm_isr`（`0x385f48`）处理 PMU 通知，原因201调用 `pm_suspend(3)`，原因203调用正常关机。`PM_AUTOSLEEP` 框架也编入，但尚未找到普通待机自动启用它的原厂控制者。**收到电源固件通知后可挂起，与用户不操作一段时间后自动挂起，是不同结论。**

原厂还有条件性的 PL 调试旁路：`10g-network-script.sh` 仅在持久存储的 `debug` 文件存在时创建 `doNotTouchPlAnd10g` 标记；应用可因此跳过普通 PL 电源切换。这不是默认开机必然执行的行为，也未检查这台设备是否存在标记。HDMI 设置及其他 PL 客户端也可能保留资源，见已有原厂审查。

因此当前确认的是：**可执行的调频后端和空闲等待路径都存在；普通待机的自动降频策略仍未找到。** 实际待机频率、整机是否深睡、热源和可节省的功耗都不能从这些离线文件确定。浅层等待中断、深度 idle、自动调频和 PL 断电是不同机制。热保护及 RAW／Black Ref 流程没有改变。

## 优化方向及边界

1. 先核原厂 Working／PL／GTH 的真实持有者、断电是否成功、HDMI 需求及调试旁路，避免把仍在工作的组件误算成空闲；原厂已设置约10秒的 Working 退场缓冲。
2. 现有扩展有可减少的定时唤醒，尤其使用过后仍轮询的音乐／录像 worker。改成明确事件唤醒需要保持开始、停止、退出和资源归还，不能直接删掉等待机制。它们不能独自解释用户报告的原厂待机发热，静态源代码审查见[扩展空闲路径](../idle_power_111/extension_idle.md)，绑定7.1.17，不冒充本轮设备测量。
3. 在驱动绑定、实际频率和恢复路径验证后，可研究普通空闲降频、拍摄／LV／渲染前恢复的 userspace 策略。当前 OPP 没显示降压，不能承诺温度或续航收益。
4. 标准自动 governor 或更深的 CPU idle 需要修改 Boot 内核及验证完整唤醒链；当前仅替换 User 的扩展包不能凭空启用未编入的内核代码。

本轮只完成调查，没有修改频率、休眠、FPGA、电源或生产固件。

## 复现

运行 Python3.12+、Capstone，以及支持 SquashFS 列表的 `7z`。先按项目构建说明准备许可范围内的原厂输入；原件不随此记录发布。需要旧 FWR／旧 User，以及已有8.03.3归档／新 User；各项 SHA 在脚本中固定，任何不符即停止。

```sh
build/native-audit-env/bin/python analysis/firmware/cpu_frequency_115/probe.py
```

脚本独立验证 Boot 分区表、uImage CRC、Image／User hash、kallsyms 标记、回调指针与实际调用；只生成 [EVIDENCE.json](EVIDENCE.json)。SquashFS 临时输入在列出后立即删除，不挂载或运行目标内容。原始字节不变时输出确定；本轮两次运行结果一致。
