# 7.0.1 验证记录

日期：2026-10-11。本轮修复独立 JPEG 和叠加合成 JPEG 的冷启动回放登记。以下结果属于静态分析和主机验证，没有控制、安装或运行相机。

- `NATIVE_JPEG_SCAN.json`：匹配原厂 User 哈希并检查 16 条指令，确认原厂 JPEG 扫描依赖同名 IIQ、卡刷新通知的顺序，以及输出路由清除 JPEG 标记的行为。
- `CURRENT_HOST_TESTS.json`：默认入口的 13 组主机检查通过，包括 30 个冷扫描场景、20 个删除身份检查、15 个同次开机回放场景、20 个工作线程等待/发布场景，以及 RAW/Black Ref 分类等回归。原厂调用、存储卡和部分 JPEG 解码端口由明确的测试替身提供。
- `SOURCE_BUILD.json`：同一源码根目录，在两个全新输出目录中分别完成开发构建和默认构建，全部 166 个对象重编译，逐对象、User 和 FWP 一致。这不是两个独立 Git 克隆的验证。
- `COMPILE.json`、`DEVELOPMENT_COMPILE.json`：两次构建的逐对象身份；没有使用历史预编译对象作为输入。
- `SOURCE_LOCK.json`、`VENDOR_LOCK.json`：实际预处理依赖和下载/生成输入；包含本版新增的冷扫描实现。
- `REPRODUCIBILITY.json`：默认构建的版本、日期和安装包哈希。
- `ORIGINAL_PIN_CHECK.json`、`ROOT_INSPECTION.json`、`LINKED_UNWIND*`、`CONTRACT_SEAL.json`：原厂指令、链接、异常展开和扩展完整性校验。

设备上仍需确认：卡上的既有 JPG 与 `DExxxxxx.JPG` 冷启动后出现在回放列表，缩略图、初始显示和放大正常；新拍一张或切换存储路由后仍能显示。双卡慢就绪、换卡和大图库也需实机检查。扫描限于原厂当前 DCIM 目录及 1024 个 JPEG 候选；XQD 长期忙会延迟 SD 补扫。

7.0 的三目录源码复现是历史结果，保存在 [上一版记录](../verification_7.0/README.md)。本版主机检查不代表 Black Ref 实拍、RAW 动态范围或独立启动失败恢复已验收。
