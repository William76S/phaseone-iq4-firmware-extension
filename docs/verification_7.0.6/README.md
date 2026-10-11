# IQ4 7.0.6：静态、主机与源码复建证据

日期2026-10-11，P1Linux/IQ 7.00.6、System 9.00.6。此目录记录两个全新输出目录的完整构建、来源选择修正及主机端口结果；同一macOS arm64源码根，不是独立克隆验证。没有本轮设备控制、安装或8K成功渲染的记录。

| 记录 | 能证明的事项 |
| --- | --- |
| [SOURCE_BUILD.json](SOURCE_BUILD.json)、[REPRODUCIBILITY.json](REPRODUCIBILITY.json) | 170对象/82 hooks开发与默认完整重编译，逐对象及User/FWP一致，exact_release_reproduced=true。 |
| [CURRENT_HOST_TESTS.json](CURRENT_HOST_TESTS.json) | 最终23组正式主机回归通过，绑定源和测试清单。 |
| [NATIVE_8K_CALLS.json](NATIVE_8K_CALLS.json) | 12连接点、108窗口共14,320字节、29请求和35来源语义检查；实际链接User的64字节pins模拟通过。 |
| [NATIVE_8K_RESOURCES.json](NATIVE_8K_RESOURCES.json) | 114项原指令检查，区分RAW数据包、mono元数据包和decoded view；不是原厂RAW处理的主机执行。 |
| [SOURCE_SELECTION_HOST.json](SOURCE_SELECTION_HOST.json) | 成功替身默认有缓存与文件双来源；只改私有副本，原请求与producer loader关闭/解锁保留；覆盖缓存单源、缺包/blob/字节数、迟到消费者和4K来源保留。 |
| [OLD_7.0.5_SOURCE_REGRESSION.json](OLD_7.0.5_SOURCE_REGRESSION.json) | 旧95c877c与同一新fixture编译成功、运行SIGABRT，新实现通过；证明主机层的旧双来源误拒回归。 |
| [JPEG_8K_STATIC_HOST.json](JPEG_8K_STATIC_HOST.json) | 当前版本、输入/额外收据hash、57项工具测试结果及设备待验收边界。 |
| [FINAL_VERIFICATION.json](FINAL_VERIFICATION.json) | 发布身份与源码/正式主机证据绑定。 |

双来源wrapper匹配不证明包已填入；新实现还验证已存在的RAW/mono槽、精确保留引用、两包及RAW blob/字节数。原厂正常采集会填包的静态证据见[来源分析](../../analysis/firmware/jpeg_7680_80/SOURCE_SELECTION.md)。真正文件单来源仍未支持，不能将缓存桥说成历史IIQ的完整文件加载。

主机consumer/renderer是明确的替身。合成异常RAII也只是fixture假设，不能证明原厂异常落点一定归还所有租用。旧版本图像decoder的主机收据只证明生成JPEG的解码兼容，不证明本版RAW渲染或相机回放。

实际尺寸、颜色/接缝、方向、耗时/峰值内存、连续工作、卡发布、JPEG Only失败保RAW、回放重启、Black Ref与关机都需精确版本实机验收；应用启动失败的独立恢复未验证。使用见[7.0.6说明](../RELEASE_7.0.6.md)，安装/禁用/回装见[交付目录](../../deploy/iq4_7.0.6/README.md)。旧版本冻结证据不改写。
