# 7.1.19验证范围

新增JPEG裁切跟随比例遮罩；本轮未连接或刷写相机。

- [双源码构建](SOURCE_BUILD.json)：196对象的开发／默认新输出逐对象、User和FWP一致，仍是同一macOS源码根；不代表独立克隆或设备启动。
- [原件窗口](ORIGINAL_PIN_CHECK.json)：159 hooks、1572原件窗口通过，没有新增原厂RAW／图像处理hook。
- [正式主机检查](CURRENT_HOST_TESTS.json)：59组通过。JPEG worker110场景，其中本轮新增6个：跟随开启、关闭、独立固定比例、24MP竖拍、读取忙重试、缺失拍摄快照。真实production policy callback分别解析所有0..8，确认只读一次、无效状态拒绝、拍后换Mask仍编码旧比例，下一张读取新比例；关闭不分配裁切缓冲，DE参考仍全幅。
- [收据](CURRENT_HOST_TESTS.json)：201组实际主机文件／生命周期场景，新增2格式×9比例的锁争用返回-1、不改out断言。配置9不进入收据或几何，失败保RAW；卡和IQP仍复制同一admitted policy。
- [生效状态快照](../../analysis/firmware/jpeg_crop_follow_113/MASK_SNAPSHOT_CHECKS.json)：实际ratio_menu实现与生产getter，在关闭／恢复记忆、八比例、透明度0、保存失败／阻塞和并发读写下检查；常规及ThreadSanitizer运行通过。持久化与原厂UI调用为测试替身。
- [菜单／配置](../../analysis/firmware/jpeg_crop_follow_113/MENU_SETTINGS_CHECKS.json)：十选项、中英文“跟随比例遮罩”、标题1270、原件菜单回调、旧v1读入、备份／未知记录保护及写入故障检查。
- [附加检查](ADDITIONAL_HOST_CHECKS.json)：61项构建／导航工具测试，最终User还通过既有延迟／待命10组182窗口和收据60窗口／13准确调用／2别名检查。

## 关键边界

Follow只在普通拍摄入队时解析当前active mode，0关闭、1..8具体比例；opacity和remembered_mode不参与。锁争用回原厂7重试，保留pending／RAW。真正没有拍摄快照的fallback不得重读当前遮罩，明确裁切失败并用准确owner清理待存，保RAW；历史／手动无快照Follow不接入，独立比例保持既有行为。

RAW和Black Ref、JPEG几何／方向、透视先处理后裁切、完整叠加参考和第二张合成策略保持。已有36个真实JPEG文件冷回放证据属于7.1.18，本轮未重跑或改这些解码路径；不把它作为7.1.19设备回放验收。IIQ+JPEG机内回放可能仍显示完整RAW节点，检查实际JPG判断裁切。

本版菜单可见性、跟随选择重启、快速换遮罩、横竖4K／24MP、卡+Capture One同时保存及DE第二张仍需实机确认。[使用](../RELEASE_7.1.19.md) · [完整规则](../features/jpeg-crop.md)
