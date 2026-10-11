# IQ4 7.0.8：静态与主机验证

本版是8K JPEG测量固件。两次完整构建来自同一macOS arm64源码根的全新输出目录；不是独立克隆/Linux复现，没有控制或安装相机。7.0.7正确图像/30–60秒的用户反馈不属于7.0.8硬件验收。

交付后已收到[用户抄录的设备计时](DEVICE_TIMING_USER_REPORT.json)：总计43,936ms，RAW处理25,992ms，渲染内余项10,186ms，最终写卡259ms。关联7.0.8的依据是交付上下文，未独立读取设备版本/包哈希或本张文件，不能替代整版硬件验收。该补充保留精确原读数及父子计时口径；下面原有构建/主机收据保持冻结。[只读性能审查](../../analysis/firmware/jpeg_7680_80/PERFORMANCE_REVIEW.md)

- [SOURCE_BUILD.json](SOURCE_BUILD.json)、[REPRODUCIBILITY.json](REPRODUCIBILITY.json)：170对象/86 hooks，开发与默认逐对象/User/FWP一致，7项构建检查通过。
- [CURRENT_HOST_TESTS.json](CURRENT_HOST_TESTS.json)：全部23组正式回归，绑定当前用例/runner和登记源；内含8个新增普通8K编码/写卡计时用例。
- [NATIVE_8K_CHECKS.json](NATIVE_8K_CHECKS.json)：16连接点、123窗口/15,836字节，29请求/35来源/31工作区/33计时ABI检查、链接产物pins模拟。
- [NATIVE_8K_RESOURCES.json](NATIVE_8K_RESOURCES.json)：114项原厂资源指令检查，原件哈希绑定。
- [PROFILE_ABI.json](PROFILE_ABI.json)、[PROFILE_ABI_BUILD.json](PROFILE_ABI_BUILD.json)、[PROFILE_ABI_DISASSEMBLY.txt](PROFILE_ABI_DISASSEMBLY.txt)：独立recipe169对象与正式对象一致，实际AArch64三桥参数转发检查；decode18参/80B栈/原x8返回96B，process第九栈参，cache第二参32bit。checker只做静态来源追踪，不执行原厂函数。
- [WORKER_TIMING_HOST.json](WORKER_TIMING_HOST.json)：额外隔离56场景，主机时间替身覆盖普通8K同步编码、单卡/备份卡写入、错误/异常、零/倒退时钟；不是设备速度读数。
- [JPEG_8K_TIMING_SCOPE.json](JPEG_8K_TIMING_SCOPE.json)：本次测量口径、源码身份和未验收边界。
- [BUILD_TOOL_TESTS.json](BUILD_TOOL_TESTS.json)：本轮57项构建工具测试执行记录。

正式渲染fixture保留16块/方向/填充stride/OOM拒绝/资源释放，并新增96字节返回和所有18参数、计时父子关系、外来调用不计数、完成冻结、后续重置和坏时钟不破坏图像流程。它没有运行真实RAW处理器。7.0.7的负对照和7项图像诊断测试保持[历史记录](../verification_7.0.7/README.md)，本轮不冒用其产物身份。

计时是整段经过时间，Render包含decode/cache/process，解码次数不等于整张RAW解压次数；Write不含目录准备/之前卡等待，Total不含初始RAW拍摄，DE附带合成可能在Total内。读数单位ms，RAM最后任务，实机读法见[8K耗时](../JPEG_8K_TIMING.md)。本版本仍需真实拍摄、页面、像素/接缝、关机及RAW/Black Ref回归。

可复跑ABI检查：依照PROFILE_ABI_BUILD.json的精确recipe重新生成对象及旁边的BUILD_RECEIPT.json，然后使用本地Capstone5解释器运行：

```sh
python3 analysis/firmware/jpeg_7680_80/native_reviewer/check_profile_abi.py --object build/jpeg-7680-analysis/profile-abi-808/render.o --linked-user build/repro7.0.8/linked/P1Linux_RatioMask_JPEG_7.00.8.bin --link-report build/repro7.0.8/linked/LINK_REPORT.json --compile-record build/repro7.0.8/COMPILE.json --output build/PROFILE_ABI.json
```

精确包身份以[安装校验](../../deploy/iq4_7.0.8/SHA256SUMS)为准；正常启动回装与独立启动失败恢复不是同一种证据。原厂文件、对象、照片、SDK和安全记录不随验证公开。
