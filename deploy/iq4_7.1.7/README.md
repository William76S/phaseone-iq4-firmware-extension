# IQ4 7.1.7 安装包

日期：2026-10-15。安装后 P1Linux／IQ 应显示 **7.01.7**，System **9.01.7**。

本版修复新增图库／JPEG与原厂卡格式化的访问竞争，并自动协调 Original／Always On 待命清理。SD 同样接入；无需为格式化手动切换待命模式。保留其他现有功能和7.1.6旋律线程修复。

安装文件：[IQ4_7.1.7.fwp](IQ4_7.1.7.fwp)。大小：14,768,804 字节。

SHA-256：`815d44def1a2baaefbb8c60c464e6f0c287592aa66f645b62f4e16bc4f3a93de`。

匹配原件为 XFSystem 8.02.0 中的 P1Linux 6.03.21。本包仅替换 Linux User；不安装内核、FPGA 或 XF／XT 机身组件。与原厂8.03.3混合安装不是本项目已验收组合，见[基线比较](../../analysis/firmware/baseline_803_95/README.md)。

沿用相机原厂卡载升级方法，保持供电，升级后核对版本。仅在已备份的卡上试格式化。测试步骤见[7.1.7说明](../../docs/RELEASE_7.1.7.md)，源码构建记录见[验证](../../docs/verification_7.1.7/README.md)。本包完成离线与主机构建检查，实际卡格式化及之后拍摄／待命仍待实机验证。

相机能正常启动时可按原厂流程回装合法取得的匹配完整原厂包；这不证明 User 无法启动时也具备独立恢复路径。本轮未连接相机或更改设备配置，未执行真实格式化。

第三方许可原文见本目录各 LICENSE、README.ijg 与 THIRD_PARTY_NOTICES。This software is based in part on the work of the Independent JPEG Group.
