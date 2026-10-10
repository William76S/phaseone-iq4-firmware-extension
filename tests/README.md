# 主机测试

在项目根目录运行 `python3 tests/run_current.py`。需要 Python 3.12+、Clang C/C++ 编译器；macOS 还需要 Xcode Command Line Tools。结果写入 `build/current-host-tests/RESULTS.json`。

默认入口由 `current_host_cases.json` 明确列出：配置持久化和故障恢复、原厂 Dual EXP +5 EV 的接口模型、存储路由/设置、容量估计、中文与语言读取、实际横向比例遮罩/辅助线，以及 Black Ref 排除与 RAW 保留。所有原厂调用由测试替身实现；这些程序不枚举或控制相机。

独立主机图像库还可用 `sh src/core/build_host.sh`、`sh src/display/build_host.sh` 或根目录 CMake/CTest 运行。其 LUT、重采样和软件画布能力不表示当前固件已经提供这些机内功能。

当前模块目录中还保留专门的错误路径、并发和文件事务测试源；编译前确认其 HOST/TEST 宏及模拟接口，不要在主机执行直接调用相机绝对地址的固件入口。当前源构建及回归结果见 `docs/verification_7.0/`。
