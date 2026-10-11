# 接入一个新功能：从源码到固件

本页使用 **7.0.2 已完成的“输出格式与原厂 RAW 模式联动”**解释真实接入过程。它不是让开发者复制地址的模板；地址、对象布局和原字节只对指定原厂输入有效。新功能必须重新证明自己的接口与生命周期。

先按 [新开发者入口](AGENT_START_HERE.md) 复现未修改基线，再读 [开发指南](DEVELOPMENT.md)。这里的“完成”指该版本源码已进入构建、静态和主机检查通过；7.0.2 的当前设备验收仍待完成。

## 范例解决的问题

JPEG Only 不应启动依赖 RAW 结果的原厂 Frame Averaging（帧平均）和 Dual EXP（曝光差融合）。同时，用户可能先打开 RAW 模式，再修改保存格式；卡慢就绪也可能在模式已打开后才恢复 JPEG Only 策略。因此只给菜单加灰不能覆盖全部边界。

实现同时检查页面入口、保存格式变更和真正的开始事件；未知或变化中的卡状态不猜成 JPEG Only。普通拍摄、Black Ref、校准及未知原厂页面保留原厂调用。两张叠加是另一功能，仍可在 RAW 输出时显示参考，但不得保存合成 JPEG。

生产模块为 [capture_mode_coupling_79](../tools/firmware/capture_mode_coupling_79/README.md)。阅读顺序是公开接口 `policy.h`、`runtime.cpp`、原件检查 `check_original.py`、运行期指令窗 `pins.h`，最后看 `test_runtime.cpp`。

## 1. 先定义行为和最小公开接口

| 函数 | 调用契约与实际用途 |
| --- | --- |
| `iq4_stock_storage_effective_output_79(format, presence, sd_mode)` | 两次验证原厂存储绑定、共享格式、卡存在状态和 SD 策略，用已有存储计划求最终输出。成功返回 1；未知返回 0且不修改输出参数。不申请卡、不扫描目录。 |
| `iq4_stock_storage_jpeg_only_79()` | 已知 JPEG Only 返回 1；包含 RAW 返回 0；未知/无卡返回 -1。不能把 -1 当成真。 |
| `iq4_capture_format_allowed_79(format)` | RAW 页面还在原厂页面栈中时拒绝切到 JPEG Only，保留当前格式。 |
| `iq4_capture_mode_show_79(manager, dialog, original)` | 精确识别两类原厂 RAW 页面；已知 JPEG Only 时用原厂双语提示替代开启。其他页面继续原 delegate。 |
| `iq4_capture_frame_start_79(handler)` | 拦截原厂帧平均 idle→Start 边界，拒绝前不修改序列状态；停止/取消不经过该门控。 |
| `iq4_capture_manager_event_79(manager, event, original)` | 仅在原厂 Dual EXP 确实激活、传感器模式匹配且为 JPEG Only 时清除 pending Start；仍委托每个原厂事件，保留就绪和其他通知。 |

头文件使用 `extern "C"` 约定导出的连接符号。生产编译目标是 AArch64，不能因为主机 C++ 编译成功就认定原厂 ABI 正确。实际参数由调用点寄存器和目标代码共同证明；函数名和反编译器自动类型只能提供线索。

复用接口的消费者也属于接入范围：

- [storage_runtime.cpp](../tools/firmware/capture_capacity_70/storage_runtime.cpp) 在格式 setter 改动配置之前调用 `iq4_capture_format_allowed_79`。
- [core.cpp](../tools/firmware/double_exposure_core_75/core.cpp) 读取有效输出，IIQ Only 时关闭合成 JPEG 保存，保留已复制的 LV 参考图。
- [本地化目录](../tools/firmware/localization_70/catalog.def) 提供中文/英文提示。

新功能有多个消费者时，应像这样提供一个范围清楚的查询或事务接口，避免 UI、worker 各自猜测卡路由。

## 2. 证明原厂调用边界，而不只找一个菜单按钮

本例绑定原厂 P1Linux 6.03.21，User SHA-256 为 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。下面是已经核对并进入 7.0.2 的三个连接点。`old_hex` 是指令在文件中的小端字节，不是显示为整数的指令码。

| 原厂 VA | 原字节 / 调用类型 | 原厂目标和入参 | 扩展符号 |
| --- | --- | --- | --- |
| `0x4e12f8` | `40003fd6`，`BLR x2` | 原 manager.show 为 `0x4e28f8`；x0=manager，x1=dialog，x2=原方法。扩展应在原 dialog.open 改 RAW 配置前判断。 | `iq4_capture_mode_show_79` |
| `0x79f8a4` | `7d010094`，`BL` | 原目标 `0x79fe98`；x0=`FrameAveragingEventHandler`。这是 idle 状态的开始分支，不是停止/取消入口。 | `iq4_capture_frame_start_79` |
| `0x792d4c` | `40003fd6`，`BLR x2` | 原 CaptureManager 事件方法为 `0x79cb08`；x0=manager，x1=event，x2=原方法。 | `iq4_capture_manager_event_79` |

第三个连接不能只判断“本次事件是 Start”或“调用前 Ready 已为真”：原厂可在一个 node-ready 回调内先变 Ready，再处理已排队 Start。因此扩展检查准确的 pending Start 与原厂 Dual 激活状态，然后保留原事件分派。这是阅读整段控制流得到的边界，而不是菜单测试能替代的证明。

静态证据由模块检查器重做：

```sh
python3 tools/firmware/capture_mode_coupling_79/check_original.py analysis/firmware/extracted/P1Linux_6.03.21.bin
```

该程序先校验完整 User 哈希，再检查派发寄存器、页面类型和开启边界、开始/就绪控制流、原 bool setter 顺序、页面栈与原厂消息/事件对象布局。它的输出明确为静态结果，不执行相机代码。已发布结果保存在 [NATIVE_MODE_COUPLING.json](verification_7.0.2/NATIVE_MODE_COUPLING.json)。

新功能应证明自己的调用者、参数、返回值、原厂锁与异常边界、以及成功/失败后的资源归属。不要将这三个地址挪作录像、LUT 或 XF 对焦入口；它们没有这种含义。

## 3. 同时设计运行期 pins 与修改点检查

本例 [pins.h](../tools/firmware/capture_mode_coupling_79/pins.h) 验证使用到的原厂接口、类型和指令窗。运行时首次通过后缓存检查结果；不匹配则不据此放行需要已知状态的操作。

运行期窗口刻意绕过本例三处已打补丁的指令，以及既有 RAW 收据 enqueue hook `0x79d300`。否则模块启动后会拿“已经改过的字节”与原字节比较，从而把正确安装判成失败。**排除不是放宽检查**：每个修改点仍由 `production_spec.json` 的原字节、链接报告和全包原指令检查精确绑定。其他窗口若跨过已登记 hook，验证器只允许该登记分支的准确差异。

新增 hook 时必须清点现有 hooks 和 pin 窗口重叠。不要删掉整段校验、接受任意分支或把 hash mismatch 改成警告。AArch64 指令修改按真实虚拟地址和 ELF 映射进行，不能普遍用 `VA - 0x400000` 计算未知原件的文件偏移。

## 4. 把源码加入构建，而不是只增加文件

[recipes.json](../tools/repro/recipes.json) 中本例为对象 **id 166**，生产总计 167 个对象：

- 源文件：`tools/firmware/capture_mode_coupling_79/runtime.cpp`。
- 编译器为准备阶段固定的 Zig，`-target aarch64-linux-gnu.2.28`、C++17、O2；保留本工程的异常展开、PIC 和 freestanding 约定。
- 公开头、pins、原厂 self-read、存储计划、本地化及 native event 接口进入实际预处理依赖闭包。
- `clean_object` 记录此版源码重编译的对象身份。`original_object` 记录对象角色/来源，文件本身不作为构建输入。
- `original_pin_header_closure` 登记该模块的 pin 头；项目头文件闭包由真实预处理结果冻结。

新对象应从兼容的当前生产 recipe 设置开始，核对需要的参数后登记一个独立 id、输出名和 depfile。不要引用其他机器上的对象路径；不要为了使用主机 `<new>` 或 STL 就无证据地引入相机没有的 C++运行库依赖。本例使用已经连接的原厂 allocator ABI，而非主机标准库。

源码变化允许通过开发模式编译，原厂和下载依赖身份仍须一致。不要手工猜新对象或新头的 SHA-256；发布冻结应从实际成功构建生成，见 [发布工作流](RELEASE_WORKFLOW.md)。

## 5. 登记连接契约与链接后检查

[production_spec.json](../tools/repro/production_spec.json) 对本例作以下登记：

| 字段 | 本例实际内容与原因 |
| --- | --- |
| `BL_hooks` | `0x79f8a4`、旧字节 `7d010094`、`original_target=0x79fe98`、目标 `iq4_capture_frame_start_79`。这里原本就是直接 BL，可验证原目标。 |
| `auxiliary_hooks` | `0x4e12f8` 和 `0x792d4c`，旧字节均为 `40003fd6`，`branch_kind=BL`，分别到 show/event wrapper。原指令是 BLR，不能伪造为已有直接 BL 来登记。 |
| `delta_from79.new_hooks` | 上面三项各登记一次，保留相同 hook 类型、地址、原字节和目标。 |
| `required_functions` | 上面六个公开函数，避免代码没连接却仍成功打包。 |
| `expected_hook_count` | 此版为 70，与实际连接数一致。 |

构建驱动用本次编译对象更新 spec 的实际连接输入，再校验分支、符号、ELF 与异常展开。不要手动将历史 `objects` 路径替换成随便找到的 `.o`。

[verify_pins.py](../tools/firmware/major_release_70/verify_pins.py) 读取 `delta_from79`，核对三个已登记 hook 的原字节、实际分支种类、分支落点和扩展符号；其余 pins 保持原厂字节。增加新的 delta 组时，连接登记和验证器必须共同认识它，不能只更新计数。新的异常展开或 hook 机制应有自己的结构检查；不要通过改动被冻结的链接后端来绕过已有约束。

## 6. 加主机用例，覆盖竞态和失败行为

[current_host_cases.json](../tests/current_host_cases.json) 中的 `capture_mode_output` 使用 C++，定义 `IQ4_MODE_COUPLING_HOST79`，编译 `runtime.cpp` 与 `test_runtime.cpp`，另用 C 编译已有存储 `plan.c`。测试入口替代原厂绝对地址调用；不能直接在主机执行相机生产入口。

本例检查了 54 种卡/格式/SD 策略组合，还检查变化中的快照、无卡/未知绑定、被 popup 覆盖的 RAW 页面、晚就绪、pending Dual Start 与 node-ready、双语提示复用/关闭、错误队列和错误线程、原厂异常以及 Black Ref 原调用保持。运行：

```sh
python3 tests/run_current.py
```

新增用例应证明用户行为和有意义的失败条件。UI worker 不能直接显示弹窗，本例只向核对过的原厂 UI 队列投递常驻事件；真正创建/显示提示发生在 UI 线程。事件和 observer 存储生命周期覆盖原厂排队引用。类似线程与缓冲条件应在设计时处理，不能等机内崩溃后才补。

本例联动了 JPEG setter 和叠加核心，因此不只跑 `capture_mode_output`；全套回归同时覆盖 JPEG worker、收据/删除、叠加缓冲和 Black Ref。测试替身通过不能替代真实触摸、实体快门、冷启动或写卡验收。

## 7. 开发构建、冻结和提交证据

确定源码不再被并行修改后，以高于当前发布的版本做完整开发构建。下面是下一修订的命令示例，日期必须使用实际构建/发布日期：

```sh
python3 tools/repro/build.py --development --app-version 7.00.3 --system-version 9.00.3 --date YYYY-MM-DD --jobs 4
```

它重新编译全部对象，检查原件和接口、生成实际源码依赖闭包、链接/验证/封装。`COMPILE.json`、`SOURCE_LOCK.json`、链接报告和包身份是本次结果；历史记录仍属于历史版本。

随后按 [发布工作流](RELEASE_WORKFLOW.md) 冻结开发构建的对象、源码依赖和产物身份，执行默认模式完整复建，比较每个对象、User 与 FWP，再整理验证记录和发布说明。默认模式不能用开发模式产物代替。更新 README、STATUS、能力记录、使用说明和 changelog 时，分别写清“进入安装物”“主机通过”和“设备通过”，不能把它们合并成一次验收。

设备验收应绑定版本与 FWP 哈希，并覆盖该功能的入口、成功、失败、退出、重启和共享资源组合。本例还需检查 JPEG Only 两类原厂 RAW 模式的提示、先打开模式再改格式、慢卡就绪、普通 RAW 和 Black Ref。在没有设备或安全恢复路线时，保留可复现候选和明确待验收项，继续独立工作；不伪造运行结果。

## 接入完成后如何审查

一个新文件出现在仓库不是接入完成。审查者应能沿着 **行为 → 公开接口 → 原厂调用证据 → 修改点/pins → recipe → 连接 spec → 测试 → 实际包身份 → 设备结果**逐项找到证据。对于本例，这条链由本页链接的模块与 [7.0.2 验证目录](verification_7.0.2/README.md) 提供；对新功能，应保留同等可定位的证据，而不是复制这个版本的地址或结论。
