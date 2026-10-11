# 从源码构建 IQ4 7.0.4 固件

本指南区分两种构建：无需相机原件的主机测试，以及从扩展源码生成可安装 `.fwp` 的完整构建。主机测试通过不能证明相机已经接受或运行固件。

当前项目修订为 **7.0.4**，P1Linux/IQ **7.00.4**、System **9.00.4**，日期 **2026-10-11**。默认构建身份和对象基线来自 `tools/repro/release.json`；安装物校验见 [7.0.4 SHA256SUMS](deploy/iq4_7.0.4/SHA256SUMS)。本轮完整源码构建、23 组主机回归和原指令检查已通过，未连接设备，机内冷启动验收待完成。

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

`tools/repro/bootstrap.py` 和 `tools/repro/build.py` 分别负责准备输入及完整构建。7.0.4 已在 macOS arm64 的同一源码根完成两次完整构建：开发模式使用 `build/repro7.00.4`，默认模式使用 `build/repro7.0.4`，均为全新输出目录。每次重编译全部 170 个对象，逐对象、User 与 FWP 一致，不依赖历史 `.o` 或旧构建收据，见 [SOURCE_BUILD.json](docs/verification_7.0.4/SOURCE_BUILD.json) 和 [REPRODUCIBILITY.json](docs/verification_7.0.4/REPRODUCIBILITY.json)。这不是两个独立源码克隆；本版新的源码克隆复现尚未验证。

历史 7.0 源码构建修订曾在 macOS arm64 的三个独立源码目录重编译全部 166 个对象，三次 User 与 FWP 逐字节相同。该三目录结果属于 7.0。Linux 构建逻辑尚未实测，不能当作已验证平台。

合法取得指定原厂包后，运行：

```sh
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tools/repro/build.py --jobs 4
```

准备工具提取并验证 User、固件容器和所需原库，准备固定版本的 Zig/OpenH264。如已有 Zig，可在准备命令增加 `--zig /path/to/zig`。使用 `--help` 查看实际参数。默认输出 `deploy/rebuilt7.0.4/IQ4_7.0.4.fwp`，构建过程保存在 `build/repro7.0.4`；已存在的输出会被拒绝，避免覆盖原件或旧证据。

原厂输入必须匹配下列身份：

| 输入 | SHA-256 |
| --- | --- |
| XFSystem 8.02.0 原厂 `.fwp` | `3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252` |
| 其中的原厂 `.fwr` | `a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300` |
| 其中的 User 应用 P1Linux 6.03.21 | `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb` |

原件不会提交到 Git。使用者应从官方渠道取得原件，交给准备工具校验和提取。任何下载失败、哈希不符、原指令不符或源构建缺项都应让工具报错，不得跳过检查或悄悄换成已编译对象。

### 当前 7.0.4 基线

修正 **8K JPEG 候选**的来源 ABI 与解码内存预算：长边 7680、保持原图比例。从仍有效的完整 RAW 缓存调用四个原厂 ROI 渲染，使用全局采样坐标拼合，再由有界的原厂 JPEG 编码器处理；4K 保留。菜单、配置、卡路由、RAW 收据和容量显示已接入。两张叠加合成继续为 4K。限制与设备验收项见 [发布说明](docs/RELEASE_7.0.4.md)。

准确产物大小和 SHA-256 见 [release.json](tools/repro/release.json)、[SHA256SUMS](deploy/iq4_7.0.4/SHA256SUMS) 与 [FINAL_VERIFICATION.json](deploy/iq4_7.0.4/FINAL_VERIFICATION.json)，完整编译记录见 [SOURCE_BUILD.json](docs/verification_7.0.4/SOURCE_BUILD.json)。此前版本的历史哈希不能识别当前包。

### 历史 7.0 源码构建修订与基线

旧 OpenH264 编译对象的调试信息包含作者电脑的绝对目录。因此，去除个人路径后不能继续要求整个对象匹配旧哈希。7.0 修订当时保留调试信息和优化设置，使用编译器的调试路径映射，将源码目录记录成相对路径，并建立独立的源码构建基线。

当时的默认构建要求对象、User 和 FWP 与 **7.0 修订基线**严格匹配，而不宣称重建修订前安装包的哈希。历史验证从源码重编译 166 个对象，完成链接、异常展开和扩展完整性检查，生成以下 7.0 产物：

| 产物 | 大小 | SHA-256 |
| --- | --- | --- |
| User 应用 | 14,214,152 字节 | `7141a5e6277cfe9e6bcffdffc85f4f551bb5fc2a8c7cce3894ac04eeefcb4956` |
| `IQ4_7.0.fwp` | 14,215,220 字节 | `ee4c77b8c6ed48c4b8514a02656b238e1f8b936906a142ade6b718f8e1fbbf94` |

新旧 7.0 User 同样大小，差异只有 59 字节，全部位于本项目的 131,072 字节只读扩展校验区域；该区域以外逐字节相同。这个区域保存扩展身份和完整性校验信息，区别不是新图像算法。历史基线与收据保存在 [docs/verification_7.0/](docs/verification_7.0/README.md) 和 [deploy/iq4_7.0/](deploy/iq4_7.0/README.md)；当前逐对象源码/命令及预处理依赖在 `tools/repro/recipes.json`。

7.0 的三个独立源码目录默认构建均已完成：166 个对象全部重新编译，每个对象匹配当时修订基线，User 和 FWP 逐字节相同。其中一次从普通 Git 克隆开始，使用默认准备命令下载官方工具链。三个目录均未预载旧对象或旧收据；由准备工具从匹配原厂包提取输入并准备工具链。验证限于 macOS arm64 和 7.0，不能替代 7.0.4 复现、设备安装、稳定性和恢复验收。

历史 7.0 源码构建修订的机内版本仍为 7.00.0，所以仅看该版本号不能区分当时原发布包与源码构建修订。7.0 历史安装包必须匹配上表哈希；当前 7.0.4 则使用自己的 [SHA256SUMS](deploy/iq4_7.0.4/SHA256SUMS)。Linux 和设备验收仍是独立待验证项。

## 当前功能的主机回归

完成准备后，从仓库根目录运行：

```sh
python3 tests/run_current.py
```

默认使用 Clang；如选择 GCC，同时指定 `CC=gcc CXX=g++ python3 tests/run_current.py`。入口编译并运行当前保留模块的主机用例，结果写入 `build/current-host-tests/RESULTS.json`。7.0.4 正式运行的 23 组记录见 [CURRENT_HOST_TESTS.json](docs/verification_7.0.4/CURRENT_HOST_TESTS.json)。保留 RAW/Black Ref 分类、存储策略、回放与 JPEG Only 清理检查；新增 4K/8K 配置、菜单、容量分桶、两张叠加的独立缩小副本，以及四块渲染、方向、失败、晚到消费者和有界编码回调检查。原厂图像/设备服务为主机替身。

本版另完成 [8K 精确接口窗口检查](analysis/firmware/jpeg_7680_80/native_reviewer/README.md)、[114项资源指令检查](analysis/firmware/jpeg_7680_80/resource/README.md)和[全包原指令检查](docs/verification_7.0.4/ORIGINAL_PIN_CHECK.json)。使用真实生产 JPEG 解码器读取主机生成的 7680 JPEG，证明解码兼容；它不证明相机 RAW 渲染或回放成功。历史重试、卡扫描与模式派发静态证据仍按原版本保留。主机模拟不能写成设备验收。

## 修改源码后构建

使用 `python3 tools/repro/navigate.py --feature ID` 和[模块地图](docs/DEVELOPMENT.md#当前模块地图)找到当前生效实现，不要按文件夹编号猜测最新代码。开发模式允许明确的对象变更，但继续核对原厂身份、原指令、ELF、异常展开和完整性检查。使用新的版本号：

```sh
python3 tools/repro/build.py --development --app-version 7.00.4 --system-version 9.00.4 --date YYYY-MM-DD --jobs 4
```

把日期占位值换成实际发布日期。开发新功能应使用高于当前 7.00.4/9.00.4 的版本号。历史 7.0 去除编译环境路径的源码构建修订保持 7.00.0，但使用独立产物身份记录。不要修改旧证据中的哈希来冒充以前的验证结果。

完整后续步骤见 [发布工作流](docs/RELEASE_WORKFLOW.md)：开发构建 → `promote.py` 预览/冻结 → 默认完整复建 → `release_bundle.py` 预览/归集 → 人工编写使用和验收说明。两工具不连接设备、不自动发布。默认工具输出必须匹配实际成功的开发产物，不能只手动改 `release.json` 的最终哈希。

## 构建应产生的证据

完整构建保存输入、工具链、源码、对象和产物的哈希，以及链接和包装检查结果。至少检查：原厂身份和所有原字节；对象来自本次源码编译；AArch64 分支、调用约定和异常展开；RAW/Black Ref 排除与清理条件；安装包中的 User 与被检查的 ELF 一致。

新构建增加 `BUILD_CONTEXT.json`，记录构建时的清单和公开驱动身份；文件在构建期间变化会报错。主机测试报告另绑定 runner、用例清单和登记源/头文件，避免将过期报告用于新的冻结。只读功能导航及发布工具的自身检查可在没有原厂包时运行：`python3 -m unittest discover -s tools/repro -p 'test_*.py'`。

构建只处理主机文件，不连接或部署相机。设备测试和恢复验证是单独阶段，见[开发指南](docs/DEVELOPMENT.md)和[发布说明](docs/RELEASE_7.0.4.md)。第三方许可文件必须保留；原厂库、字体、SDK、备份、照片和安全记录不得随构建日志或附件发布。

## 隐私清理后的重新获取

仓库历史曾重写以移除个人路径和旧试验产物；7.0 发布和验证资料继续保留，当前修订为 7.0.4。持有清理前历史的克隆应先保存自己的未提交修改，再重新克隆；不要把旧历史 merge 回新分支。个人改动应作为经过检查的新补丁应用，不能连同旧构建日志、备份或私人路径再次推送。
