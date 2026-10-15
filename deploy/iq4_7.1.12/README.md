# IQ4 7.1.12 安装包

日期：2026-10-15。P1Linux／IQ：7.01.12；System：9.01.12。

修复主界面延迟拍摄快捷入口空页，补齐Always On的第二条原厂秒数绘制路径，并加入倒计时期间再次短按快门取消。停止由原厂计时owner处理；到期提交后的曝光不撤回，取消后的迟到通知不重新拍照。原厂RAW、Black Ref、Ready和实际采集计时不变。

安装文件：[IQ4_7.1.12.fwp](IQ4_7.1.12.fwp)，14,847,179字节。

SHA-256：`584c5761c1657f8a6411bfc4e10e1dde1ed77fe0ea070237e29c7806038c63e5`。

沿用原厂卡载升级与供电要求。安装后检查两个延迟设置入口、待命秒数、倒计时第二次短按取消和下一次正常拍摄；[使用与试测](../../docs/RELEASE_7.1.12.md)。192对象双完整构建一致，53组正式主机检查通过；本轮未连接相机，实际效果仍待确认。[验证](../../docs/verification_7.1.12/README.md)

匹配原件为XFSystem8.02.0中的P1Linux6.03.21，仅替换Linux User。未安装内核／FPGA／机身组件；原厂8.03.3变化和未验收混合组合见[比较](../../analysis/firmware/baseline_803_95/README.md)。正常启动时可以原厂流程回装合法取得的匹配完整原厂包；这不证明User无法启动时具备独立恢复路线。安全记录及校准未改。

第三方许可原文保留在本目录。This software is based in part on the work of the Independent JPEG Group.
