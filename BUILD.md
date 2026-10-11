# 从源码构建 IQ4 7.0.9 固件

本指南区分两种构建：无需相机原件的主机测试，以及从扩展源码生成可安装 `.fwp` 的完整构建。主机测试通过不能证明相机已经接受或运行固件。

当前候选固件 **7.0.9**，机内 P1Linux/IQ **7.00.9**、System **9.00.9**，日期 **2026-10-12**。默认构建身份跟随 `tools/repro/release.json`；本版两次完整构建与精确产物身份已核对，校验入口为 [7.0.9 SHA256SUMS](deploy/iq4_7.0.9/SHA256SUMS)。新增约 24MP 的原厂小倍率处理分支；本轮未连接设备，实际图像、耗时与稳定性仍待实机验证。

## 获取源码和工具

```sh
git clone https://github.com/William76S/phaseone-iq4-firmware-extension.git
cd phaseone-iq4-firmware-extension
```

需要 Git、Python **3.12 或更新版本**、POSIX shell。主机测试还需要 C11、C++17 编译器和 `ar`；macOS 可使用 Xcode Command Line Tools，Linux 可使用 Clang 或 GCC。AArch64 固件模块使用固定版本的 Zig 工具链；不要把主机 CPU 架构误认为相机 CPU 架构。

## 不依赖原厂固件的主机测试

```sh
sh src/core/build_host.sh
sh src/display/build_host.sh
```

默认使用 `clang++`，也可设置 `CXX=g++`。这些测试检查图像核心、比例几何、尺寸和显示处理。已发布的 7.0 源码曾在新的 Git archive 目录运行，核心 83 项、显示 50 项通过，记录见[主机验证](docs/verification_7.0/HOST_LIBRARIES.json)。卡、相机和 UI 端口中的模拟实现不能作为实际写卡、Black Ref、动态范围或相机启动证据。

## 完整固件构建

`tools/repro/bootstrap.py` 和 `tools/repro/build.py` 分别负责准备输入与完整构建。本版在macOS arm64同一源码根两个全新目录完成170对象/86 hooks的完整源码构建：开发 `build/repro7.00.9`、默认 `build/repro7.0.9`。两次7项构建检查全部通过，每个对象、User和FWP逐字节相同，`exact_release_reproduced=true`，结果见[SOURCE_BUILD.json](docs/verification_7.0.9/SOURCE_BUILD.json)、[REPRODUCIBILITY.json](docs/verification_7.0.9/REPRODUCIBILITY.json)。未加载旧.o；两输出不是独立源码克隆，Linux与设备另验。

历史 7.0 源码构建修订曾在 macOS arm64 的三个独立源码目录重编译全部 166 个对象，三次 User 与 FWP 逐字节相同。该三目录结果属于 7.0。Linux 构建逻辑尚未实测，不能当作已验证平台。

合法取得指定原厂包后，运行：

```sh
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tools/repro/build.py --jobs 4
```

准备工具提取并验证User、容器和所需原库，准备固定版Zig/OpenH264；已有Zig时准备命令可加 `--zig /path/to/zig`。使用 `--help` 查看实际参数。当前默认输出为 `deploy/rebuilt7.0.9/IQ4_7.0.9.fwp`，过程保存在 `build/repro7.0.9`；已存在输出被拒绝，避免覆盖原件和旧证据。

原厂输入必须匹配下列身份：

| 输入 | SHA-256 |
| --- | --- |
| XFSystem 8.02.0 原厂 `.fwp` | `3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252` |
| 其中的原厂 `.fwr` | `a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300` |
| 其中的 User 应用 P1Linux 6.03.21 | `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb` |

原件不会提交到 Git。使用者应从官方渠道取得原件，交给准备工具校验和提取。任何下载失败、哈希不符、原指令不符或源构建缺项都应让工具报错，不得跳过检查或悄悄换成已编译对象。

### 当前 7.0.9 候选版

JPEG Size 保留 4K、8K，并新增“2400万像素”。新模式调用原厂倍率不大于 0.5 的处理分支，以一次完整 RAW 区域请求生成 JPEG；151MP 输入的目标为 5660×4245。来源长边须至少 11320 像素，Sensor+ 等更小来源不作为这一路的输入。普通 RAW、Black Ref、原有存储卡路由及 4K 双重曝光合成策略保持原实现。

本版检查了小倍率分支的资源布局、请求坐标和完成通知。失败时保留原始 IIQ，不把未完成的 JPEG 当作成功发布。JPEG 耗时页面区分实际测量的 8K／24MP 来源；8K 仍使用 16 块处理，本版 24MP 使用一次完整区域请求。操作与验证范围见 [发布说明](docs/RELEASE_7.0.9.md)和 [JPEG 耗时说明](docs/JPEG_8K_TIMING.md)。这一接通方式尚未获得 24MP 实机结果，不能承诺图像正确或导出提速。

本版 User 为 14,326,552 字节，SHA-256 `3bcf2191b09a81b4320a4d6b5028a5edfc5bdb72b9837fea94736edbd01b33ec`；FWP 为 14,327,620 字节，SHA-256 `369bb5be8935c3efcff6363b5e84c173ec2392898a15da1bda67660fcfdb5954`。身份见 [release.json](tools/repro/release.json)、[SHA256SUMS](deploy/iq4_7.0.9/SHA256SUMS)、[FINAL_VERIFICATION.json](deploy/iq4_7.0.9/FINAL_VERIFICATION.json)。

### 历史 7.0 源码构建修订与基线

旧 OpenH264 编译对象的调试信息包含作者电脑的绝对目录。因此，去除个人路径后不能继续要求整个对象匹配旧哈希。7.0 修订当时保留调试信息和优化设置，使用编译器的调试路径映射，将源码目录记录成相对路径，并建立独立的源码构建基线。

当时的默认构建要求对象、User 和 FWP 与 **7.0 修订基线**严格匹配，而不宣称重建修订前安装包的哈希。历史验证从源码重编译 166 个对象，完成链接、异常展开和扩展完整性检查，生成以下 7.0 产物：

| 产物 | 大小 | SHA-256 |
| --- | --- | --- |
| User 应用 | 14,214,152 字节 | `7141a5e6277cfe9e6bcffdffc85f4f551bb5fc2a8c7cce3894ac04eeefcb4956` |
| `IQ4_7.0.fwp` | 14,215,220 字节 | `ee4c77b8c6ed48c4b8514a02656b238e1f8b936906a142ade6b718f8e1fbbf94` |

新旧 7.0 User 同样大小，差异只有 59 字节，全部位于本项目的 131,072 字节只读扩展校验区域；该区域以外逐字节相同。这个区域保存扩展身份和完整性校验信息，区别不是新图像算法。历史基线与收据保存在 [docs/verification_7.0/](docs/verification_7.0/README.md) 和 [deploy/iq4_7.0/](deploy/iq4_7.0/README.md)；当前逐对象源码/命令及预处理依赖在 `tools/repro/recipes.json`。

7.0 的三个独立源码目录默认构建均已完成：166 个对象全部重新编译，每个对象匹配当时修订基线，User 和 FWP 逐字节相同。其中一次从普通 Git 克隆开始，使用默认准备命令下载官方工具链。三个目录均未预载旧对象或旧收据；由准备工具从匹配原厂包提取输入并准备工具链。验证限于 macOS arm64 和 7.0，不能替代 7.0.9 复现、设备安装、稳定性和恢复验收。

历史 7.0 源码构建修订的机内版本仍为 7.00.0，所以仅看该版本号不能区分当时原发布包与源码构建修订。7.0历史安装包必须匹配上表哈希；7.0.9冻结后的身份见[SHA256SUMS](deploy/iq4_7.0.9/SHA256SUMS)。Linux和设备验收仍需单独完成。

## 当前功能的主机回归

完成准备后，从仓库根目录运行：

```sh
python3 tests/run_current.py
```

默认使用 Clang；GCC 需同时指定 `CC=gcc CXX=g++ python3 tests/run_current.py`。结果写入 `build/current-host-tests/RESULTS.json`。本版 23 组正式主机回归、57 项构建工具测试通过，见 [CURRENT_HOST_TESTS.json](docs/verification_7.0.9/CURRENT_HOST_TESTS.json) 和 [BUILD_TOOL_TESTS.json](docs/verification_7.0.9/BUILD_TOOL_TESTS.json)。新增 11 个 24MP worker 用例覆盖一次完整区域请求、原厂完成尺寸回写、旋转、资源不足、来源门槛、异常结果与失败后保留 RAW。4K／8K、菜单、卡路由、收据、RAW／Black Ref、回放与合成用例保留。

本版 [24MP 原厂接口检查](analysis/firmware/jpeg_24_native_81/README.md)核对 61 条指令、15 个窗口／1704 字节。[8K 精确接口检查](analysis/firmware/jpeg_7680_80/native_reviewer/README.md)核对 16 个连接点、123 个窗口／15,836 字节，以及 29 项请求、35 项来源、31 项工作区、33 项计时 ABI 语义；[资源检查](analysis/firmware/jpeg_7680_80/resource/README.md)的 114 项及[全包原指令检查](docs/verification_7.0.9/ORIGINAL_PIN_CHECK.json)也通过。证据绑定当前源码与 User，主机替身不证明原厂异常跳转或真实像素结果。

历史 7.0.7 去掉 OOM 保护的负对照在主机检查中失败，见[旧记录](docs/verification_7.0.7/WORKSPACE_GUARD_HOST.json)。该结果作为历史保留，不代替当前候选的资源、设备和恢复验收。

## 修改源码后构建

使用 `python3 tools/repro/navigate.py --feature ID` 和[模块地图](docs/DEVELOPMENT.md#当前模块地图)找到当前生效实现，不要按文件夹编号猜测最新代码。开发模式允许明确的对象变更，但继续核对原厂身份、原指令、ELF、异常展开和完整性检查。使用新的版本号：

```sh
python3 tools/repro/build.py --development --app-version 7.00.10 --system-version 9.00.10 --date YYYY-MM-DD --jobs 4
```

把日期占位值换成实际发布日期。7.00.10／9.00.10 是下一修订示例，开发版本必须高于当前冻结的app/system。旧版本源码构建身份保持在其历史收据中，不能覆盖成新结果。

完整后续步骤见 [发布工作流](docs/RELEASE_WORKFLOW.md)：开发构建 → `promote.py` 预览/冻结 → 默认完整复建 → `release_bundle.py` 预览/归集 → 人工编写使用和验收说明。两工具不连接设备、不自动发布。默认工具输出必须匹配实际成功的开发产物，不能只手动改 `release.json` 的最终哈希。

## 构建应产生的证据

完整构建保存输入、工具链、源码、对象和产物的哈希，以及链接和包装检查结果。至少检查：原厂身份和所有原字节；对象来自本次源码编译；AArch64 分支、调用约定和异常展开；RAW/Black Ref 排除与清理条件；安装包中的 User 与被检查的 ELF 一致。

新构建增加 `BUILD_CONTEXT.json`，记录构建时的清单和公开驱动身份；文件在构建期间变化会报错。主机测试报告另绑定 runner、用例清单和登记源/头文件，避免将过期报告用于新的冻结。只读功能导航及发布工具的自身检查可在没有原厂包时运行：`python3 -m unittest discover -s tools/repro -p 'test_*.py'`。

构建只处理主机文件，不连接或部署相机。设备测试和恢复验证是单独阶段，见[开发指南](docs/DEVELOPMENT.md)和[发布说明](docs/RELEASE_7.0.9.md)。第三方许可文件必须保留；原厂库、字体、SDK、备份、照片和安全记录不得随构建日志或附件发布。

## 隐私清理后的重新获取

仓库历史曾重写以移除个人路径和旧试验产物；7.0历史验证继续保留，当前候选固件为 7.0.9。持有清理前克隆先保存个人改动，再重新克隆；不把旧历史merge回来，不再次推送私人目录、备份或旧日志。
