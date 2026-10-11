# IQ4 7.0.24：透视校正状态诊断

2026-10-12 · P1Linux/IQ **7.00.24** · System **9.00.24**。

7.0.23 的用户实机反馈：JPEG Only 拍摄后，相机回放仍未拉正，退出再进入并放大也无改善；菜单显示“校正JPEG已保存”和 8.7 deg。尚未取得卡上的 JPEG，因此不能确定是文件本身未变换还是回放问题。不能把此前的主机检查或“已保存”文字当作校正成功验收。

## 本版改动

- “拍摄俯仰角 / Capture Pitch”改为显示 JPEG worker 实际取得的本张照片角度，与后续 LV 角度独立。此前“上次俯仰角”实际显示的是最近 LV 读数。
- 精确零俯仰使用原图时，显示“零俯仰：已保存原图 / Zero Pitch: Original Saved”，不再显示已校正。
- 拍摄时未开启、没有本次拍摄角度的旧文件导出，分别显示原因，不沿用上一张的成功状态。
- 角度与状态存于同一原子记录；新 JPEG 操作清除旧记录。

本版保留 7.0.23 的角度读取和像素变换；**尚未修复或验证用户报告的未拉正现象**。用途是区分真实零角度、非零角度已走重采样、未开启和无拍摄记录，避免再次盲改方向或读取随后的实时角度。

## 一次诊断

保持原来正常横向、零移轴和实际焦距设置，开启左侧建筑图标，JPEG Only 或 IIQ+JPEG 新拍一张带竖直线条的倾斜画面。等待保存完成，读取“上张JPEG”和“拍摄俯仰角”。此角度现在应保持不随移动相机改变。RAW、Black Ref、录像、JPEG尺寸与存储策略均无改变。

[安装与恢复](../deploy/iq4_7.0.24/README.md) · [验证记录](verification_7.0.24/README.md)

## English

This diagnostic build reports the capture angle actually passed to JPEG processing, rather than the last Live View angle. A zero-angle passthrough, disabled correction and an export without a capture receipt have distinct statuses. The previous user's JPEG Only replay remained uncorrected despite a saved status; the root cause is still unconfirmed. The capture-angle source and image transformation have not changed. This release does not claim to fix the reported image result.
