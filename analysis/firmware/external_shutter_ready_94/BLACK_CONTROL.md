# IQ4 外部机械快门：原厂 BlackControl 与低延迟文案

2026-10-12。仅静态读取匹配的原厂 P1Linux 6.03.21 User；没有连接、控制或写入相机，没有修改生产代码或固件。原件 SHA-256 为 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`，长度 11874544 字节。地址均为该 ELF 的虚拟地址；本报告所列窗口在第一个 PT_LOAD 中，文件偏移为 VA−0x400000。

## 可确定的结论

`BlackControlSet` 不是已经证明可用于恢复 IQ3 Zero Latency 的独立设置。原厂 `BlackReferenceSettingsHandler` 根据黑参考设置重新计算它。直接固定该字段可能被原厂设置事件覆盖，而且会改变黑参考控制输入；目前不能以此实现“始终等待同步信号”。

原厂仍有 `Prepare Low Latency Capture` 与 `LEMO Black/Low Latency Pin` 的英文文案，但本轮没有定位前者的有效菜单、枚举对象、执行后端或超时行为。文案存在不能证明 IQ4 上仍保留可用的 IQ3 零延迟功能，也不能证明能无限保持传感器曝光就绪。

## BlackControl 的具体证据

原厂设置组构造窗口 `0x57eecc–0x57ef34` 将以下名字绑定到对象：

| 设置组内偏移 | 名称 | 构造器 | 初始枚举值 |
| --- | --- | --- | --- |
| `+0xf28` | `BlackControl`，类型 `BlackControlSet` | `0x580eb4` | 4 |
| `+0x1008` | `BlackReferenceMethod` | `0x581004` | 1 |
| `+0x10e8` | `BlackReferenceGeneration` | `0x581154` | 0 |

`BlackReferenceSettingsHandler` 构造器 `0x6a93c8` 使用名称字符串 `0xc04cc0`，注册 `+0x10e8` 与 `+0x1008` 的原厂事件，再执行 `0x6a94ac`。其事件入口 `0x6a9488` 也执行同一计算。

`0x6a94ac–0x6a951c` 读取 `BlackReferenceGeneration` 和 `BlackReferenceMethod`，调用 `0x6a951c`，再以 `0x58ef48` 向 `BlackControl` 写入结果。`0x6a951c–0x6a95bc` 的映射为：

| 条件 | BlackControl 输出值 |
| --- | --- |
| `BlackReferenceMethod == 2` | 4 |
| 其余方法且 `BlackReferenceGeneration == 0` | 0 |
| 其余方法且 `BlackReferenceGeneration == 1` | 3 |
| 其余方法且 `BlackReferenceGeneration == 2` | 1 |
| 其余方法且 `BlackReferenceGeneration == 3` | 2 |
| 不识别的 generation | 记录原厂警告后返回 0 |

本轮没有进一步确证上述数值各自对应的用户可见选项，不给它们猜测名称。`0xc04ce0` 的警告是 `BlackReferenceGenerationToBlackControl: Unknown black reference generation setting`，与指令路径相符。

## 低延迟文案与传感器睡眠

英文语言表在 `0xc128f0–0xc12930` 保留了以下 presentation ID 与字符串指针：

| ID | 文案 | 字符串 VA |
| --- | --- | --- |
| `0x49b` | `LEMO Black/Low Latency Pin` | `0xc0d928` |
| `0x49c` | `Black/Wake-up Control` | `0xc0d948` |
| `0x49d`、`0x49e` | `Prepare Low Latency Capture` | `0xc0d960` |

这些只构成语言表证据。尚未确证使用 `0x49d`／`0x49e` 的活跃 UI 或控制路径，也没有确证其为消费菜单、维修入口或残留文案。

另外，原厂确实存在各传感器自己的进入／退出睡眠函数：IMX211 `0x813674`、IMX461 `0x818f10`、IMX411 `0x81f9dc`。它们按布尔参数执行不同分支，通过传感器寄存器接口写入控制值并记录 `Enter Sensor Sleep`／`Exit Sensor Sleep`。对应虚表函数指针分别为 `0xd8dda0`、`0xd8eee8`、`0xd90030`。因此“保持应用或屏幕唤醒”和“保持传感器可以立刻接收机械快门同步”确实涉及不同层级。

本轮未定位传感器睡眠函数在外部机械快门拍摄状态机中的全部调用点，不能断言阻止 sleep 就能让同步触发成功。仍缺：曝光准备、等待 X-sync、拍后重新准备、取消、等待超时、模式退出、传感器温度与黑参考更新的完整证据。持续曝光就绪的耗电、温度变化和画质影响均未测量；这里不提供猜测数值。

配套 [BLACK_CONTROL_STATIC.json](BLACK_CONTROL_STATIC.json) 记录原件身份、窗口哈希、映射和未知项，可在原件上重新读取核对。它证明原厂指令与数据存在，不能代替设备验证。
