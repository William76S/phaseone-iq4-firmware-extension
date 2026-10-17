# 从源码构建 IQ4 固件

本指南区分两种构建：无需相机原件的主机测试，以及从扩展源码生成可安装 `.fwp` 的完整构建。主机测试通过不能证明相机已经接受或运行固件。

当前候选 **7.5**（包版本 **7.5.2**），P1Linux/IQ **7.05.2**、System **9.05.2**，日期 **2026-10-17**。系统设置仅保留动态调频开关，并独立保存选择；首次默认关闭。已移除功耗调试页及其独立采样线程。精确大小、哈希、完整构建与检查结果以[release.json](tools/repro/release.json)和[验证记录](docs/verification_7.5.2/README.md)为准。本轮离线未刷写，原厂RAW与Black Ref流程保持。

本版仅持久化开／关偏好，原可见频率和策略副本仍只存本次启动RAM；每次开机重新读取硬件。已绑定的原厂JPEG worker首次等待时独立恢复偏好，无须进入菜单。启用后策略线程每秒只取一次CPU／I/O等待增量，繁忙且已在工作档时跳过整份频率元数据扫描。空闲时逐级降低，CPU负载升高时快速升档，原厂资源请求和扩展工作开始前直接恢复原性能。它不是整机休眠实现。相关源码、同步与失败边界见[模块说明](tools/firmware/power_policy_117/README.md)。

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

`tools/repro/bootstrap.py`和`tools/repro/build.py`负责准备输入和完整构建。7.5.2开发输出为 `build/repro7.05.2`，默认完整复建使用全新 `build/repro7.5.2`；所有对象必须从当前源码编译，不加载旧.o。开发与默认构建应各通过全部检查，逐对象、User和FWP一致；实际结果见[SOURCE_BUILD](docs/verification_7.5.2/SOURCE_BUILD.json)与[REPRODUCIBILITY](docs/verification_7.5.2/REPRODUCIBILITY.json)，数量和精确身份以[release.json](tools/repro/release.json)为准。同一macOS arm64源码根的两个新输出目录不是独立克隆或Linux／设备验证。

历史 7.0 源码构建修订曾在 macOS arm64 的三个独立源码目录重编译全部 166 个对象，三次 User 与 FWP 逐字节相同。该三目录结果属于 7.0。Linux 构建逻辑尚未实测，不能当作已验证平台。

合法取得指定原厂包后，运行：

```sh
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tools/repro/build.py --jobs 4
```

准备工具提取并验证User、容器和所需原库，准备固定版Zig/OpenH264；已有Zig时准备命令可加 `--zig /path/to/zig`。使用 `--help` 查看实际参数。当前默认输出为 `deploy/rebuilt7.5.2/IQ4_7.5.2.fwp`，过程保存在 `build/repro7.5.2`；已存在输出被拒绝，避免覆盖原件和旧证据。

原厂输入必须匹配下列身份：

| 输入 | SHA-256 |
| --- | --- |
| XFSystem 8.02.0 原厂 `.fwp` | `3dfb12c9417d60a0838a5abbfe3adccba2f242a79bab5f9ffa312be097571252` |
| 其中的原厂 `.fwr` | `a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300` |
| 其中的 User 应用 P1Linux 6.03.21 | `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb` |

原件不会提交到 Git。使用者应从官方渠道取得原件，交给准备工具校验和提取。任何下载失败、哈希不符、原指令不符或源构建缺项都应让工具报错，不得跳过检查或悄悄换成已编译对象。

XFSystem 8.03.3 的新 User 为 P1Linux 6.04.4，不能替代上述构建输入。实际包内 IQ4 的其他 18 个组件及 XF 固件字节相同，但 User 地址已变化，XShutter Code 也已更新；现有扩展覆盖安装不保留新版 User 改动。新基线移植和混合安装尚未验收，不能只修改哈希准入。[实际比较与复现](analysis/firmware/baseline_803_95/README.md)

### 当前7.5功能与边界

Camera → Standby Mode 提供 Original／原版、Always On／总是待命；每次开机默认 Original。仅对非 XF、电子快门关闭、LV 关闭的普通外接机械快门同步准入，排除 Dual EXP、Frame Averaging 等特殊模式。当前按原厂黑参考配置严格匹配两套普通照片计划及对应曝光阶段，保留原厂曝光、读出、Black Ref、取消及电源／热保护；本张RAW成功入队与Done完成后才能重新准备。已验证LV请求暂时暂停并保留选择；退出LV且原厂清理、全部LV关闭状态和环境核对完成后恢复；这不支持LV与机械待命同时运行。读出、Black Ref和再次准备仍有忙窗口，忙时触发不保证接收；冷启动首张、空闲后首张、连续机械同步、延迟及长期温度／耗电均待实机。[本版说明](docs/RELEASE7.5.2.md) · [实现范围](tools/firmware/low_latency_preparation_96/README.md)

透视校正通过LV左侧建筑图标开启，长按设置焦距；普通新拍4K/24MP JPEG按本张原厂拍摄准备阶段冻结的俯仰拉正，不校正滚转。RAW、Black Ref和DE合成图保持原路径。当前限150MP横拍／竖拍／倒置、零移轴，开关和焦距仅当前开机有效；[功能与接口](tools/firmware/perspective_90/README.md)。比例遮罩保留17:6、透明度、开关记忆、缩放及辅助线；配置ID8追加，既有ID含义不变。[安装与恢复](deploy/iq4_7.5.2/README.md)

现有Manual／手动白平衡：原Custom3枚举7改为手动标签，当前WB图标显示K；LV左侧已有WB入口与IQ Settings使用各自的原厂菜单对象，共用草稿和后端。Temperature为2500–10000 K／步进10、50或100 K，Tint为−30至+30／步进0.1、0.5或1。编辑与长按不写设置，Apply提交一次请求，在原厂SettingsHandlers队列完成设置事务并核对当前WB及Custom3的RAM值后报告已应用；这不是存储确认。写入前必须成功保留不可覆盖的私有原值快照。彩色传感器表不可用、单色或未知类型显示不可用，不猜增益。[手动WB合同与验收](docs/features/manual-white-balance.md)

继续保留7.0.11的修复：冷启动补扫传入原厂要求的目录，核对真实搜索句柄及有效字符串；模式限制提示重排800×480逻辑画布既有控件，显式中英文换行并隐藏#000。RAW模式门控、Black Ref和JPEG Only成功发布后清理条件保持。[7.0.27历史说明](docs/RELEASE_7.0.27.md)

JPEG Size只有4K及“2400万像素”（扩展值0/2），native enum继续1。24MP从完整RAW走原厂≤0.5小倍率单次ROI，14204×10652输入目标5660×4245，源长边≥11320；Sensor+和历史IIQ重新加载不支持。仅在24MP处理后采用有界RGBA字节1/2/3打包、mono行复制及完整consumer fence后无旋转描述符交换，旋转不走交换捷径。4Kpacker、RAW解码、校准、Black Ref、native processing和质量100保持。

旧v1完整合法choice1只读加载为4K，不在启动时写回，后续成功setter才原子保存并备份。普通保存/容量只接受0/2；历史8K实现和冻结验证保留。计时页13行含RGB/mono打包并支持准确新拍普通4K/24MP，模式冻结，切菜单不改名，重启清空。渲染含解码/缓存/处理/打包，父子项不相加。[操作与边界](docs/features/jpeg-8k.md)、[测量](docs/JPEG_8K_TIMING.md)

当前User／FWP大小和SHA-256以[release.json](tools/repro/release.json)、[SHA256SUMS](deploy/iq4_7.5.2/SHA256SUMS)与[最终身份](deploy/iq4_7.5.2/FINAL_VERIFICATION.json)为准。7.0.9用户反馈24MP能跑／9781ms属于旧版；本版手动WB、冷启动回放、对话框字体／布局及完整稳定性仍需设备验证。正常关机重启的白平衡保存必须单独验收。

### 历史 7.0 源码构建修订与基线

旧 OpenH264 编译对象的调试信息包含作者电脑的绝对目录。因此，去除个人路径后不能继续要求整个对象匹配旧哈希。7.0 修订当时保留调试信息和优化设置，使用编译器的调试路径映射，将源码目录记录成相对路径，并建立独立的源码构建基线。

当时的默认构建要求对象、User 和 FWP 与 **7.0 修订基线**严格匹配，而不宣称重建修订前安装包的哈希。历史验证从源码重编译 166 个对象，完成链接、异常展开和扩展完整性检查，生成以下 7.0 产物：

| 产物 | 大小 | SHA-256 |
| --- | --- | --- |
| User 应用 | 14,214,152 字节 | `7141a5e6277cfe9e6bcffdffc85f4f551bb5fc2a8c7cce3894ac04eeefcb4956` |
| `IQ4_7.0.fwp` | 14,215,220 字节 | `ee4c77b8c6ed48c4b8514a02656b238e1f8b936906a142ade6b718f8e1fbbf94` |

新旧 7.0 User 同样大小，差异只有 59 字节，全部位于本项目的 131,072 字节只读扩展校验区域；该区域以外逐字节相同。这个区域保存扩展身份和完整性校验信息，区别不是新图像算法。历史基线与收据保存在 [docs/verification_7.0/](docs/verification_7.0/README.md) 和 [deploy/iq4_7.0/](deploy/iq4_7.0/README.md)；当前逐对象源码/命令及预处理依赖在 `tools/repro/recipes.json`。

7.0 的三个独立源码目录默认构建均已完成：166 个对象全部重新编译，每个对象匹配当时修订基线，User 和 FWP 逐字节相同。其中一次从普通 Git 克隆开始，使用默认准备命令下载官方工具链。三个目录均未预载旧对象或旧收据；由准备工具从匹配原厂包提取输入并准备工具链。验证限于 macOS arm64 和 7.0，不能替代当前版本复现、设备安装、稳定性和恢复验收。

历史 7.0 源码构建修订的机内版本仍为 7.00.0，所以仅看该版本号不能区分当时原发布包与源码构建修订。7.0历史安装包必须匹配上表哈希；7.5.2冻结后的身份见[SHA256SUMS](deploy/iq4_7.5.2/SHA256SUMS)。Linux和设备验收仍需单独完成。

## 当前功能的主机回归

完成准备后，从仓库根目录运行：

```sh
python3 tests/run_current.py
```

默认使用Clang；GCC需同时指定 `CC=gcc CXX=g++ python3 tests/run_current.py`。结果写入 `build/current-host-tests/RESULTS.json`。正式用例清单为 `tests/current_host_cases.json`；实际执行数量、源码绑定与结果查[CURRENT_HOST_TESTS](docs/verification_7.5.2/CURRENT_HOST_TESTS.json)和[工具及额外主机检查](docs/verification_7.5.2/ADDITIONAL_HOST_CHECKS.json)。手动WB需分别覆盖原厂转换端口替身、Custom3异步通知／队列、RAM读回／回退、私有快照失败、两处独立UI树、共享草稿及Apply。真实传感器、AArch64转换、UBIFS、LV和图像效果不由这些替身证明。

既有冷启动扫描目录合同、无真实搜索句柄重试、有效字符串、旧源码负对照、中英文提示及54种存储组合继续保留。既有24MP packing／边界、4K只读计时匹配、小倍率完成回写、四旋转、来源门槛、OOM、超时晚到、配置迁移／备份、卡路由、收据、Black Ref与合成回归仍须用当前源码运行；旧7.0.11结果不计作本版重新执行。

原厂接口与资源证据见[小倍率分析](analysis/firmware/jpeg_24_native_81/README.md)、[历史目录中的当前native检查器](analysis/firmware/jpeg_7680_80/native_reviewer/README.md)及[资源检查](analysis/firmware/jpeg_7680_80/resource/README.md)。7.0.10历史基线[JPEG检查](docs/verification_7.0.10/NATIVE_JPEG_CHECKS.json)18连接点/131窗口/16732字节、[低倍率检查](docs/verification_7.0.10/NATIVE_24MP_CHECKS.json)61指令、[packing检查](docs/verification_7.0.10/NATIVE_PACKING_CHECKS.json)69项及[资源检查](docs/verification_7.0.10/RESOURCE_CHECKS.json)114项通过，[链接packing确认](docs/verification_7.0.10/PACKING_LINKED.json)记录两处调用与实际NEON，[PROFILE_ABI](docs/verification_7.0.10/PROFILE_ABI.json)核对三个native计时桥；主机替身不证明原厂异常跳转、真实像素或速度。 这些补充静态和链接收据保留7.0.10身份，不声称是当前版本重新执行结果；本版源／产物／正式主机身份以7.5.2收据为准。

历史 7.0.7 去掉 OOM 保护的负对照在主机检查中失败，见[旧记录](docs/verification_7.0.7/WORKSPACE_GUARD_HOST.json)。该结果作为历史保留，不代替当前候选的资源、设备和恢复验收。

## 修改源码后构建

使用 `python3 tools/repro/navigate.py --feature ID` 和[模块地图](docs/DEVELOPMENT.md#当前模块地图)找到当前生效实现，不要按文件夹编号猜测最新代码。开发模式允许明确的对象变更，但继续核对原厂身份、原指令、ELF、异常展开和完整性检查。使用新的版本号：

```sh
python3 tools/repro/build.py --development --app-version 7.05.2 --system-version 9.05.2 --date YYYY-MM-DD --jobs 4
```

把日期占位值换成实际发布日期。项目版本7.5.2、app 7.05.2／system 9.05.2仅为下一修订示例，尚未发布；当前候选版本为7.5.2，检查完成情况以本版收据为准。项目版本用于发布标签、默认复建和交付目录，app/system用于机内版本，开发输出目录使用app版本。开发版本必须高于当前冻结的app/system。旧版本源码构建身份保持在其历史收据中，不能覆盖成新结果。

完整后续步骤见 [发布工作流](docs/RELEASE_WORKFLOW.md)：开发构建 → `promote.py` 预览/冻结 → 默认完整复建 → `release_bundle.py` 预览/归集 → 人工编写使用和验收说明。两工具不连接设备、不自动发布。默认工具输出必须匹配实际成功的开发产物，不能只手动改 `release.json` 的最终哈希。

## 构建应产生的证据

完整构建保存输入、工具链、源码、对象和产物的哈希，以及链接和包装检查结果。至少检查：原厂身份和所有原字节；对象来自本次源码编译；AArch64 分支、调用约定和异常展开；RAW/Black Ref 排除与清理条件；安装包中的 User 与被检查的 ELF 一致。

新构建增加 `BUILD_CONTEXT.json`，记录构建时的清单和公开驱动身份；文件在构建期间变化会报错。主机测试报告另绑定 runner、用例清单和登记源/头文件，避免将过期报告用于新的冻结。只读功能导航及发布工具的自身检查可在没有原厂包时运行：`python3 -m unittest discover -s tools/repro -p 'test_*.py'`。

构建只处理主机文件，不连接或部署相机。设备测试和恢复验证是单独阶段，见[开发指南](docs/DEVELOPMENT.md)和[当前限制](docs/KNOWN_ISSUES.md)。第三方许可文件必须保留；原厂库、字体、SDK、备份、照片和安全记录不得随构建日志或附件发布。

## 隐私清理后的重新获取

仓库历史曾重写以移除个人路径和旧试验产物；7.0历史验证继续保留，当前候选固件为7.5.2。持有清理前克隆先保存个人改动，再重新克隆；不把旧历史merge回来，不再次推送私人目录、备份或旧日志。
