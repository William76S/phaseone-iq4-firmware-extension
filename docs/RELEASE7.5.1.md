# 7.5.1：单SD JPEG保存与菜单精简

日期：2026-10-17。P1Linux/IQ 7.05.1，System 9.05.1。仅更新Linux User应用。

## 改动

- 修复只有SD、或XQD不可用且RAW写入SD时，IIQ+JPEG没有启动JPEG任务的问题。补接SD RAW保存完成后的JPEG排队；覆盖4K与2400万像素、IIQ+JPEG与JPEG Only。完成后正常释放照片记录，尺寸菜单可重新设置。
- 移除JPEG耗时、JPEG质量、JPEG状态，以及透视校正的预览状态和上张JPEG显示。JPEG编码质量仍为100，保留尺寸、裁切、联机传输和透视参数设置。
- 核对单SD自动主存储策略：Archive、JPEG Only副卡用途和Overflow不能作为单卡分工；没有可用XQD时回到Primary。当前原厂菜单仍可能列出这些项，切换会被归一回Primary，未新增灰显效果。
- 保留7.5的动态调频开关与持久化，不更改频率策略、RAW像素、黑参考或校准。

## 设置说明

目前“XQD Storage”是扩展保存格式的历史名称，实际选择IIQ、JPEG或两者；“SD Storage”决定双卡用途。只有SD时，选择IIQ+JPEG并让SD作为Primary即可。双卡都可用、两处都选择JPEG Only时，两卡各存JPEG；所有必需JPEG成功后才清理本次临时RAW，失败保留RAW。

## 验证与设备确认

[构建及主机验证](verification_7.5.1/README.md)与[原厂触发分支证据](../analysis/firmware/sd_jpeg_118/README.md)分开记录。本版未连接或刷写相机，不能把主机结果称为实机修复验收。

安装后先使用单SD，选择IIQ+JPEG、4K，拍一张并等保存完成，确认同目录有IIQ/JPG且JPEG尺寸可切换；随后可检查24MP、JPEG Only和XQD禁用的组合。无需再抄录已移除的调试菜单。
