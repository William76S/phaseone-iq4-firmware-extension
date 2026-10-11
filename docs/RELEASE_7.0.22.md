# IQ4 7.0.22：105mm焦距

2026-10-12 · P1Linux/IQ **7.00.22** · System **9.00.22**。

透视辅助→镜头焦距新增105mm，位于100mm和110mm之间。菜单数量自动从焦距数组计算，避免增加选项时漏更新循环或分配大小。保留7.0.21左侧快捷入口修复。

**当前仍只绘制LV辅助框，不会拉正LV图像，也不会修改保存的JPEG。**“仅预览”是能力说明，并不是可以切到照片校正的模式。RAW像素及已有JPEG流程未改动。

[安装包与恢复](../deploy/iq4_7.0.22/README.md) · [主机验证](verification_7.0.22/README.md)

33组正式回归和最终User入口模拟通过，两次完整构建一致；105mm的机内操作尚未实测。

## English

Adds the missing 105mm option between 100mm and 110mm. The focal-option count is derived from the array. Perspective Guide still only draws an LV outline; it does not warp the live image or saved JPEGs. The left-toolbar fix remains. Host tests and reproducible builds pass; current hardware confirmation is pending.
