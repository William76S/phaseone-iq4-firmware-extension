# 主机测试

在项目根目录运行 `python3 tests/run_current.py`。需要 Python 3.12+、Clang C/C++ 编译器；macOS 还需要 Xcode Command Line Tools。结果写入 `build/current-host-tests/RESULTS.json`。

默认入口由 `current_host_cases.json` 明确列出：配置持久化和故障恢复、原厂 Dual EXP +5 EV 的接口模型、存储路由/设置、容量估计、中文与语言读取、实际横向比例遮罩/辅助线、Black Ref 排除与 RAW 保留，以及 JPEG 冷启动登记、同次开机回放、删除身份和工作线程重试。所有原厂调用由测试替身实现；这些程序不枚举或控制相机。

JPEG 回放测试会读取经过哈希检查的原厂 User 指令作为模拟输入，先按 `BUILD.md` 运行准备命令。清单中的 `c_sources` 独立使用 C 编译器，随后与 C++ 测试链接；`runs` 列出同一程序的不同场景，不降低警告检查等级。

独立主机图像库还可用 `sh src/core/build_host.sh`、`sh src/display/build_host.sh` 或根目录 CMake/CTest 运行。其 LUT、重采样和软件画布能力不表示当前固件已经提供这些机内功能。

当前模块目录中还保留专门的错误路径、并发和文件事务测试源；编译前确认其 HOST/TEST 宏及模拟接口，不要在主机执行直接调用相机绝对地址的固件入口。当前源码构建及回归结果见 [7.0.2 验证记录](../docs/verification_7.0.2/README.md)。

新运行报告增加 `cases_manifest`、`runner`、`tested_source_members` 和 `all_passed`。它绑定正式用例、显式测试源及登记的生产源/头文件，运行期间变更会使检查失败；这不是主机编译器完整预处理闭包。主机 SDK 路径用占位符记录，原厂端口仍是测试替身。

源码导航和发布工具有独立纯 Python 回归：`python3 -m unittest discover -s tools/repro -p 'test_*.py'`。它们使用仓库清单和隔离的临时文件，不需要原厂包或相机。发布工具的模拟收据不是完整新版本发布或设备验收；真实流程见 [RELEASE_WORKFLOW](../docs/RELEASE_WORKFLOW.md)。
