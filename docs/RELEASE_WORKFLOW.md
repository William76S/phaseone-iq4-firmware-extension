# 从功能修改到可复现交付

本页是维护者的源码发布流程。它处理主机文件，不安装相机、不自动推送 GitHub，也不把主机成功标成实机验收。当前冻结测试版为 **7.1.22 / 7.01.22 / 9.01.22 · 2026-10-17**，精确身份由 [release.json](../tools/repro/release.json) 决定；下面的 **7.1.23 / 7.01.23 / 9.01.23 仅为下一修订示例**，尚未发布。执行时先核对当前清单，再为实际修改选择更高版本和全新输出目录。

## 1. 定位并修改功能

先按 [接入指南](AGENT_START_HERE.md) 复现当前基线，再用只读导航定位实际生产代码：

```sh
python3 tools/repro/navigate.py --list
python3 tools/repro/navigate.py --feature manual-white-balance
python3 tools/repro/navigate.py --feature jpeg
python3 tools/repro/navigate.py --feature jpeg-crop --json
python3 tools/repro/navigate.py --feature output-policy --json
```

导航动态读取 recipes、连接 spec 和主机测试清单。`modules.json` 只声明阅读入口，不复制产物哈希；`project_closure_only_anchors` 表示已进入实际预处理闭包但没有逐对象归属记录，不能据此猜对象。`lut-host` 是主机原型，不能当作固件已提供 LUT。

7.1.18 的 JPEG Crop 是复用入口的例子：新增配置对象196，中心裁切辅助代码由现有卡保存／联机对象编译，菜单接入现有JPEG尺寸页。7.1.19新增Follow设置及对现有Ratio Mask getter的读取，总计仍为196个对象、159个hooks。配置9必须在拍摄入队解析成具体0..8，导航加入真实getter头和菜单源；导航必须从当前recipe解析这些映射，不能因新增一个功能名就虚构新hook或修改原字节pins。该版59组固件主机用例和61项工具测试的结果属于离线验证，设备验收独立记录。Follow降级处理需写入发布说明：成功保存两个不同旧选项以轮换当前／备份记录，同值重试不会消除备份中的新值。

按 [实际接入范例](ADDING_A_FEATURE.md) 登记源码、公开接口、hook、原字节/pins、连接符号和行为测试。资源设计参考 [生命周期图](RESOURCE_LIFECYCLES.md)。不要通过修改历史证据或降低原件检查让新代码“通过”。

## 2. 完整开发构建和主机检查

停下对生产源、构建清单的并行编辑，再执行：

```sh
python3 tools/repro/build.py --development --app-version 7.01.23 --system-version 9.01.23 --date YYYY-MM-DD --jobs 4
python3 tests/run_current.py
python3 -m unittest discover -s tools/repro -p 'test_*.py'
```

日期必须换成实际 ISO 日期。开发版本必须高于当前 app 与 system；三个版本的职责见 [BUILD](../BUILD.md)。如输出目录已存在，只清理该次生成的目录，保留原件和需要的证据。

开发构建默认输出 `build/repro7.01.23/` 与 `deploy/rebuilt7.01.23/`。它从源码重编译全部对象，继续校验原厂输入、原指令、ABI、异常展开和打包。必须检查 `CHECKS.json` 全部成功，不能只检查最后有没有 FWP。

新构建另存 `BUILD_CONTEXT.json`，绑定当时的 recipes、连接 spec、发布基线和构建驱动；编译期间更改这些文件会使构建失败。源码与实际头文件闭包仍由 `SOURCE_LOCK.json` 绑定，两者不能互相代替。

主机报告现在绑定测试清单、runner、显式测试源及登记的生产源/头文件，并检查运行期间未改变。它不是主机编译器完整依赖图，也不是不可伪造的硬件证明。需要原件的模块检查器应单独重做；导航列出的额外测试不会自动加入正式 runner。

## 3. 冻结成功开发构建

先预览，确认变更只来自预期源码和新版本：

```sh
python3 tools/repro/promote.py --development-build build/repro7.01.23 --package deploy/rebuilt7.01.23 --project-version 7.1.23 --revision feature-name
```

默认只验证和打印计划。旧构建缺少 `BUILD_CONTEXT.json` 时重新构建，不能手工补一份上下文来伪装其来源。工具拒绝过期源码、变化的清单、对象/包哈希不符、失败检查及不是开发模式的产物。

核对计划后，维护者用 `--apply` 执行冻结：

```sh
python3 tools/repro/promote.py --development-build build/repro7.01.23 --package deploy/rebuilt7.01.23 --project-version 7.1.23 --revision feature-name --apply
```

它在 `build/release-promotions/7.1.23/` 保留三份清单的前像和冻结计划，再更新：

| 文件 | 更新内容 |
| --- | --- |
| `recipes.json` | 本次 `clean_object`、项目源/头文件身份、实际依赖闭包和原指令头身份。 |
| `production_spec.json` | 本次编译对象身份；保留已经登记的 hooks、ABI、aliases 和连接约束。 |
| `release.json` | 版本、日期、对象数量和实际 User/FWP 大小与哈希；设备验收保持 false。 |

`original_object` 是历史角色标识，原厂 loader proof 用它匹配对应 recipe；工具保留其全部字段，绝不能将它当作旧对象输入或随意覆盖。下载/生成的第三方输入身份也保持原约束。

单个文件以替换方式写入，写入失败会尝试恢复三份前像；这不是跨文件的系统级原子事务。进程被强制终止后，先对照备份和 Git 差异恢复一致状态。冻结成功还不是最终交付，必须继续默认复建。

## 4. 默认模式独立复建

```sh
python3 tools/repro/build.py --jobs 4
python3 tests/run_current.py
```

按上一步冻结示例7.1.23后，默认输出改为 `build/repro7.1.23/` 和 `deploy/rebuilt7.1.23/`，每个对象和最终 User/FWP 必须匹配刚冻结的基线。两次构建输出目录不同；它们仍可能位于同一源码根，不能称独立克隆复现。需要证明新克隆或 Linux 可复现时，在该环境另行完整构建并保存记录。

## 5. 归集可公开证据和安装物

先预览，再使用 `--apply`：

```sh
python3 tools/repro/release_bundle.py --development-build build/repro7.01.23 --development-package deploy/rebuilt7.01.23 --build build/repro7.1.23 --package deploy/rebuilt7.1.23 --host-results build/current-host-tests/RESULTS.json
```

工具比较开发与默认构建的实际对象、User、FWP和源码成员，核对完整正式主机用例、当前默认清单、原指令检查及产物身份。`--apply` 创建新的 `docs/verification_7.1.23/` 与 `deploy/iq4_7.1.23/`；目标已存在则拒绝，不覆盖以前的发布。

只归集允许的 JSON 收据、安装包、校验和及第三方许可；原厂 User、库、SDK、私人配置、照片和恢复备份不在复制范围内。私人绝对路径会让归集失败，应修正记录的生成方式并重新运行，不能删除关键错误记录冒充通过。SDK 等主机路径采用明确占位符。

按本次实际修改编写安装目录 README、使用说明、更新日志和验证 README；更新产品介绍、STATUS、HANDOFF、`evidence/CAPABILITIES.json`。归集工具不替人编造功能说明。设备测试另存精确版本、安装包哈希、操作和结果，未测试的组合明确待验收。

## 6. GitHub 发布

公开前检查 `git diff --check`、实际差异、链接及私人信息；确认安装包 SHA256SUMS 与基线一致，第三方许可齐全。只有用户授权发布时才提交、推送、打标签或创建 Release。可使用 `gh release create` 并以 `--notes-file` 提交完整发布说明，上传后再次核对 GitHub asset digest。

文档或主机工具维护本身不自动增加固件版本、不重发旧 Release；只有实际固件变更完成构建和冻结后，才更新对应发布身份。

## 常见失败的处理

| 拒绝原因 | 应做的事 |
| --- | --- |
| 原件/原指令不符 | 停止该构建，查清输入版本或新增接口证据。不要跳过校验。 |
| 开发期间源或清单改变 | 确认编辑完成，舍弃这次生成输出后完整重建。 |
| 默认对象或最终包不一致 | 比较工具链、recipe、源码闭包与两个编译记录；不得以开发包冒充默认复建。 |
| 主机报告过期或缺用例 | 使用当前源码和正式清单重新运行；静态、额外测试独立登记。 |
| 相机恢复路径不明 | 暂停对应设备写入，继续离线工作；正常启动后的回装不证明应用启动失败时也可恢复。 |
