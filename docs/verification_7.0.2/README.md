# 7.0.2 验证记录

日期2026-10-11。本版修改拍后立即回放的JPEG重试和保存格式与拍摄模式联动。所有本轮证据属于静态或主机层，没有控制或安装相机。

- NATIVE_JPEG_RETRY.json：精确原件哈希和27处指令；原厂4K编码前忙返回7、256项pending、15次处理计数、计时器和回绕搜索。不是模拟器执行。
- NATIVE_MODE_COUPLING.json：原厂模式派发、页面列表、开始事件和警告控件的ABI证据。
- NATIVE_JPEG_SCAN.json：沿用冷启动回放的16处原厂扫描与通知指令验证。
- CURRENT_HOST_TESTS.json：18组正式主机检查；32个worker场景、51组RAW收据、叠加缓冲交错、54种卡/格式组合、原厂模式提示与Black Ref分类等。实际传感器、原厂服务和卡端口由测试替身提供；RAW收据使用真实主机临时文件inode。
- SOURCE_BUILD.json、COMPILE.json、DEVELOPMENT_COMPILE.json、REPRODUCIBILITY.json：两个全新输出目录分别重编译167个对象并核对User/FWP。只有一个源码根，当前版本独立源码克隆未验证。
- SOURCE_LOCK.json、VENDOR_LOCK.json：实际预处理依赖与下载/生成输入。
- ORIGINAL_PIN_CHECK.json、ROOT_INSPECTION.json、LINKED_UNWIND*、CONTRACT_SEAL.json：原厂指令、链接、异常展开与扩展完整性验证。

需要设备验收：立即六宫格后JPEG补写、失败保留RAW；XQD/SD的JPEG Only原厂RAW模式限制；IIQ Only参考叠加与合成关闭；重启回放、卡就绪/移除、三种格式、Black Ref实拍。当前未测RAW动态范围、XF所有实体快门、长期录像和独立启动失败恢复。

[7.0.1证据](../verification_7.0.1/README.md)与[7.0独立构建证据](../verification_7.0/README.md)保留其历史版本含义。
