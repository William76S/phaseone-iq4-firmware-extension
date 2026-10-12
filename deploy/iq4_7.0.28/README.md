# IQ4 7.0.28 JPEG 联机测试版

2026-10-13 · P1Linux/IQ **7.00.28** · System **9.00.28**。

[IQ4_7.0.28.fwp](IQ4_7.0.28.fwp)，14628899 字节，SHA-256：
`4a93e8c65b35918457c606b144b3b859a2a5665d790905ceaabba6b7c5f38bb9`

## 安装与测试

保留照片、XFSystem.set、当前可用包及精确原厂包，使用稳定供电。完整基线仍为 XFSystem 8.02.0，本包仅替换 User，未移植 8.03.3。此前使用本项目 7.x 且基线未改时，沿用已有卡载升级流程：运行 `shasum -a 256 -c SHA256SUMS`，将 FWP 放在 XQD 根目录，通过原厂固件更新菜单安装，重启核对版本和日期。

先插卡测试 4K JPEG Only：Capture One 联机新拍一张，检查电脑实际目录是否收到可打开的 JPG、没有对应 IIQ。随后测试 IIQ+JPEG、24MP，最后再测试无卡。新状态位于**存储设置 → JPEG 尺寸 → 联机传输**（Storage Setup → JPEG Size → Tether Transfer）。“电脑已接收”是协议确认；仍需检查文件实际落盘并能打开。

本版已完成源码双构建、41 组主机检查和原厂接口静态检查，**尚未完成真实相机／Capture One 联机验收**。有卡照片输出和联机输出分别记录成功；失败不伪造保存成功。无卡传输失败时，未传出的照片可能只在 RAM 中，不要以重启作为保照片的恢复方法。

## 禁用与恢复

选择 IIQ Only 使用原厂 IIQ 联机传输。需要完整回退时，在应用正常运行的情况下通过原厂菜单回装保留的 [7.0.27](../iq4_7.0.27/README.md)。这不等于已经验证应用无法启动时也能独立恢复。

[详细变更和测试步骤](../../docs/RELEASE_7.0.28.md) · [验证证据](../../docs/verification_7.0.28/README.md)

This software is based in part on the work of the Independent JPEG Group.
