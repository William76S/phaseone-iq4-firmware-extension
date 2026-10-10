# 7.0 源码构建修订的验证记录

这些记录描述历史 7.0 发布物的静态与主机验证，不包含相机安装或画质验收。当前 7.0.1 的结果见 [本版记录](../verification_7.0.1/README.md)。

- `SOURCE_BUILD.json`：三个不同源码目录生成相同 User/FWP 的结果。
- `COMPILE.json`：166 个对象均重新编译，并与当前发布基线匹配。
- `SOURCE_LOCK.json`、`VENDOR_LOCK.json`：实际编译依赖与下载/生成输入的身份。
- `REPRODUCIBILITY.json`：默认构建的精确安装包身份。
- `BYTE_EQUIVALENCE.json`：与原发布 7.0 User 比较，仅扩展校验区的 59 字节改变，区域外完全一致。
- `ORIGINAL_PIN_CHECK.json`、`ROOT_INSPECTION.json` 和 `LINKED_UNWIND*`：原指令、ELF 段、链接与异常展开检查。
- `CONTRACT_SEAL.json`：扩展完整性校验区的生成记录。
- `CURRENT_HOST_TESTS.json`：配置保存、+5 EV、存储、容量、中文、横幅遮罩/辅助线及 Black Ref 分类的当前回归。
- `HOST_LIBRARIES.json`：独立图像核心和显示几何库的 83/50 项主机测试；这些库不代表机内 LUT 功能。
- `BLACK_REF_HOST.json`：普通及 ASan/UBSan 的 Black Ref 分类测试。使用模拟传感器/原厂服务，不能证明实际动态范围。
- `DEVELOPMENT_BUILD.json`：使用显式新版本 7.00.1/9.00.1 的完整开发构建；这是构建工具测试，未发布或安装。

`camera_accessed`、`target_executed`、`hardware_acceptance` 等字段应按其记录范围解释。历史算法命名或 F1/F3/F4 字段属于机器证明的兼容标识，当前功能范围见项目根目录 `README.md`。
