# IQ4 7.0.24：透视校正与拍摄状态

2026-10-12 · P1Linux/IQ **7.00.24** · System **9.00.24**。

用户已确认 **7.0.24解决了此前JPEG未拉正的问题**。这是用户实机结果，见[反馈记录](verification_7.0.24/DEVICE_USER_REPORT.json)。此前JPEG Only回放未拉正、状态显示已校正与8.7deg的观察保留为历史；未独立取得卡上JPEG或核验设备安装包哈希。

## 本版改动

- “拍摄俯仰角 / Capture Pitch”改为显示 JPEG worker 实际取得的本张照片角度，与后续 LV 角度独立。此前“上次俯仰角”实际显示的是最近 LV 读数。
- 精确零俯仰使用原图时，显示“零俯仰：已保存原图 / Zero Pitch: Original Saved”，不再显示已校正。
- 拍摄时未开启、没有本次拍摄角度的旧文件导出，分别显示原因，不沿用上一张的成功状态。
- 角度与状态存于同一原子记录；新 JPEG 操作清除旧记录。

本版保留7.0.23的角度读取和像素变换。用户确认拉正已工作，但此前图像观察的具体原因未独立查实，不能把状态修正推断成像素算法修正。当前成功反馈不覆盖全部焦距、正负俯仰、4K/24MP或存储组合。

## 使用与状态查看

保持原来正常横向、零移轴和实际焦距设置，开启左侧建筑图标，JPEG Only 或 IIQ+JPEG 新拍一张带竖直线条的倾斜画面。等待保存完成，读取“上张JPEG”和“拍摄俯仰角”。此角度现在应保持不随移动相机改变。RAW、Black Ref、录像、JPEG尺寸与存储策略均无改变。

[安装与恢复](../deploy/iq4_7.0.24/README.md) · [验证记录](verification_7.0.24/README.md)

## English

The user confirms that JPEG straightening works in 7.0.24. This version reports the capture angle actually passed to JPEG processing and gives zero-angle passthrough, disabled correction and missing capture receipts distinct statuses. The angle source and image transformation are unchanged; the cause of the earlier image observation has not been independently established. This is user-reported feature success, not complete compatibility or recovery acceptance.