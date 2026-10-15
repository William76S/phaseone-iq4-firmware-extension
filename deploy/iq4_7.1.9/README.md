# IQ4 7.1.9 安装包

日期：2026-10-15。安装后P1Linux／IQ应显示 **7.01.9**，System **9.01.9**。

本版调整Always On的快门秒数显示：扩展实际持有普通拍摄主体且原厂CaptureExposing状态持续时隐藏累加秒数，静态快门图标保留。这包括该状态的初段实际曝光；长曝光、Black Ref、Delay Capture及Original显示保留，原厂采集和计时不改。包含竖拍透视、卡维护及其他既有功能。

安装文件：[IQ4_7.1.9.fwp](IQ4_7.1.9.fwp)。大小：14,771,724字节。

SHA-256：`cc4632fbf9d09072ad17f3a4b12cf89a77b308408eebe37b46fa74d950f17d99`。

匹配原件为XFSystem 8.02.0中的P1Linux 6.03.21。本包仅替换Linux User，不安装内核、FPGA或XF／XT机身组件。原厂8.03.3的User／XShutter变化及未验收混合组合见[基线比较](../../analysis/firmware/baseline_803_95/README.md)。

沿用相机原厂卡载升级方法，保持供电，升级后核对版本。先检查Always On等待期间不再累加秒数，再确认机械单次触发、Original恢复及正常关机；[完整试测](../../docs/RELEASE_7.1.9.md)。本轮未访问设备，原厂指令与主机通过不代表相机显示或持续待命已验收。[构建与验证](../../docs/verification_7.1.9/README.md)

相机正常启动时可按原厂流程回装合法取得的匹配完整原厂包；这不证明User无法启动时具备独立恢复路线。本轮不更改设备配置、安全记录或校准。

第三方许可原文见本目录各LICENSE、README.ijg与THIRD_PARTY_NOTICES。This software is based in part on the work of the Independent JPEG Group.
