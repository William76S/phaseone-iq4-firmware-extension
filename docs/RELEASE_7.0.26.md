# IQ4 7.0.26：DE合成跟随JPEG尺寸

2026-10-12 · P1Linux/IQ **7.00.26** · System **9.00.26**。

此前普通JPEG虽然可以选24MP，但两张叠加另有强制缩4K步骤，因此`DExxxxxx.JPG`始终只有4K。本版删除这一步，直接使用两张普通照片各自渲染出的同尺寸RGB合成。

| JPEG Size | 普通JPEG | DE合成JPEG |
| --- | --- | --- |
| 4K | 原厂4K | 4K |
| 24MP／2400万像素 | 5660×4245（正常150MP横向） | 5660×4245 |

合成仍使用现有透明度、线性光混合与质量100编码，没有放大4K或重新渲染第三张RAW。第一张RGB复制到自有缓冲，第二张只在处理时借用，合成原地写入首张副本。普通两张JPEG输入和RAW像素不改。DE合成不应用普通JPEG的俯仰校正，保持原有两张叠加含义。

保存格式必须含JPEG，且打开两张叠加的“保存合成图”。仅IIQ仍只提供LV参考。请在一轮两张之间保持相同JPEG尺寸；不匹配时不生成合成图。失败或内存不足不会拿4K冒充24MP，普通照片按原保存策略处理。既有卡路由、回放、删除和JPEG Only清理条件保持。

全局首图RGB预算从64MiB变为72,080,100字节，足以保留一张24MP；四个配对槽不能各占一份无限增长。显示小预览仍保持原上限，编码输出继续使用既有100MiB上限。实际相机峰值和新增合成耗时尚未测量。

34组主机检查通过，新增真实24MP像素的核心/混合测试及旧实现负对照；61项发布工具检查通过。两次完整构建各173对象、101 hooks，逐对象/User/FWP相同。**未连接、刷写或实机验收本版。** [详细验证](verification_7.0.26/README.md)

继续基于XFSystem8.02.0的精确User原件，未移植8.03.3；Dual EXP长曝光修正及其他现有功能保留。[安装与恢复](../deploy/iq4_7.0.26/README.md)

## English

DE composite JPEGs now follow JPEG Size. The previous dedicated 24MP-to-4K downsample is removed. A 24MP pair uses the actual 5660×4245 RGB inputs, blending into an owned copy of the first image without changing either ordinary input. 4K stays 4K. Keep the same size for both shots; a mismatch or allocation failure refuses the composite while ordinary outputs retain their existing handling. The aggregate first-image budget is 72,080,100 bytes, not a separate full budget per pair. Existing storage, replay, RAW and Black Ref paths remain. Host checks and reproducible builds pass; camera size, image quality, memory, latency and replay remain unverified for this release.
