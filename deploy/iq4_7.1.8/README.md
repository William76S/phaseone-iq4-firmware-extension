# IQ4 7.1.8 安装包

日期：2026-10-15。安装后 P1Linux／IQ 应显示 **7.01.8**，System **9.01.8**。

本版修复透视校正竖拍JPEG及LV框的轴向，冻结本张拍摄方向，并补齐编码后失败终止处理。4K／24MP、仅JPEG／IIQ+JPEG共用规则；仍仅俯仰校正，RAW与Black Ref保持。包含7.1.7的卡维护兼容性及其他原有功能。

安装文件：[IQ4_7.1.8.fwp](IQ4_7.1.8.fwp)。大小：14,771,564 字节。

SHA-256：`734ea2bc0bb3563b4efae572b21abf3ea546d2b079399e2cc8701fa2476fa3b6`。

匹配原件为 XFSystem 8.02.0 中的 P1Linux 6.03.21。本包仅替换 Linux User；不安装内核、FPGA 或 XF／XT 机身组件。原厂8.03.3的User/XShutter变化和未验收混合组合见[基线比较](../../analysis/firmware/baseline_803_95/README.md)。

沿用相机原厂卡载升级方法，保持供电，升级后核对版本。试测步骤见[7.1.8说明](../../docs/RELEASE_7.1.8.md)，先确认两侧竖拍、4K／24MP的JPEG实际保存与方向，然后正常关机。构建结果见[验证](../../docs/verification_7.1.8/README.md)。本轮未访问设备，不能把主机通过称为相机保存／关机验收。

相机能正常启动时可按原厂流程回装合法取得的匹配完整原厂包；这不证明 User 无法启动时也具备独立恢复路径。本轮没有更改设备配置、安全记录或校准。

第三方许可原文见本目录各 LICENSE、README.ijg 与 THIRD_PARTY_NOTICES。This software is based in part on the work of the Independent JPEG Group.
