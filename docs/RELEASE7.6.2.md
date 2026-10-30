# IQ4 7.6.2 · 数码变焦居中与LUT取景优化

2026-10-26。P1Linux/IQ **7.06.2**，System **9.06.2**。

- 修复44×33、135、APS-C取景向右下偏移、大片黑屏的问题。缩放时同步原厂平移范围，再按所选画幅居中适配；保持比例与原有触摸操作。
- 降低LV LUT重复计算：后台预计算、复用完全相同的颜色结果，高噪声画面自动选择更合适的路径。保持画面分辨率和颜色精度，每帧不分配内存；预算不足继续原算法。
- 保留7.6.1的录像准备与JPEG联机复用修复。数码变焦仅影响取景；原RAW、Black Ref、JPEG保存内容、遮罩和录像源规则保持。

84组360次主机回归、61项工具检查、内存/未定义行为检查通过；210对象两次源码构建完全一致，仅数码变焦和LUT核心两个对象变化。2/33/65点表的18组完整RGB8颜色域对照逐字节一致；原厂ARM64指令模拟复现并验证了居中修复。

主机33点LUT测试中，彩色渐变每帧2.78→0.99ms，带轻噪声渐变2.84→2.04ms；65点表高噪声收益有限，纯随机最坏用例略慢。这些是Mac计算时间，不能换算成IQ4帧率。本版尚未刷机验收。

安装后重点确认三档数码变焦居中，以及使用同一LUT时取景是否更流畅。沿用既有FWP安装方式，本包更新Linux User应用。[安装包](../deploy/iq4_7.6.2/IQ4_7.6.2.fwp) · [验证](verification_7.6.2/README.md) · [实现及数据](../analysis/firmware/lv_lut_zoom_149/README.md)

## English

Fixes off-center digital-format zoom by updating the native pan bounds before applying the translation. Accelerates Live View LUT processing with exact partial interpolation and strength-tagged color reuse, with bounded memory and a fallback for noisy images. JPEG grading and capture paths are unchanged. Full host regressions, selected native ARM64 geometry emulation and two matching source builds passed. Camera frame-rate and visual acceptance remain pending.
