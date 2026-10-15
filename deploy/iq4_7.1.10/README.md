# IQ4 7.1.10 安装包

日期：2026-10-15。安装后P1Linux／IQ应显示 **7.01.10**，System **9.01.10**。

本版为进入LV后的Always On保留选择：LV期间暂时暂停机械待命，显示“实时取景中暂停”，原厂触屏／XT快门和录像输入可用；退出LV且原厂清理、全部LV关闭及准备条件满足后自动准备一次。Original／主动中止／关机／热保护或非LV错误取消恢复。没有实现同时LV取景与机械同步曝光。包含待命秒数、竖拍透视和卡维护等原有修复。

安装文件：[IQ4_7.1.10.fwp](IQ4_7.1.10.fwp)。大小：14,772,531字节。

SHA-256：`ecaea27e47521442655aa697938da099a6366baab4405e3be7554c20b79e147b`。

匹配原件为XFSystem 8.02.0中的P1Linux 6.03.21。本包仅替换Linux User，不安装内核、FPGA或XF／XT机身组件。原厂8.03.3的User／XShutter变化及未验收混合组合见[基线比较](../../analysis/firmware/baseline_803_95/README.md)。

沿用相机原厂卡载升级方法，保持供电，升级后核对版本。先检查LV中原厂输入，再退出LV验证自动准备及第一次单次机械触发；[完整试测](../../docs/RELEASE_7.1.10.md)。返回拍摄页或菜单勾选不代表传感器已准备；本轮未访问设备，实际切换和首张仍待确认。[构建与验证](../../docs/verification_7.1.10/README.md)

相机正常启动时可按原厂流程回装合法取得的匹配完整原厂包；这不证明User无法启动时具备独立恢复路线。本轮不更改设备配置、安全记录或校准。

第三方许可原文见本目录各LICENSE、README.ijg与THIRD_PARTY_NOTICES。This software is based in part on the work of the Independent JPEG Group.
