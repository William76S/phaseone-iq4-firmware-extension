# IQ4 7.1.3

2026-10-14 · P1Linux/IQ **7.01.3** · System **9.01.3**。

[IQ4_7.1.3.fwp](IQ4_7.1.3.fwp)，14,656,140字节。SHA-256：`cad10e08977a075436b9efa058df0f4185003b2ab43fcaccb42eafc6f051ef8f`。

修正Always On误拒原厂另一种正常照片计划导致退回Original的问题，对应7.1.2实机读数“拍摄计划不符合，2/2/6”。严格匹配计划与曝光阶段，保留RAW、Black Ref和真实完成收据。主机验证通过，实机结果待确认。

## 安装和验证

1. 保留当前可用固件、匹配原厂包、照片和XFSystem.set，保持稳定供电。可在本目录运行 `shasum -a 256 -c SHA256SUMS`。
2. 将FWP放入卡根目录，经原厂菜单更新，重启核对 **7.01.3**。本包基于XFSystem8.02.0／P1Linux6.03.21，仅替换User，未移植8.03.3。
3. 保持前次黑参考配置与同步线，普通RAW、LV关闭、ES关闭、其他拍摄工具关闭；主菜单→相机→待命模式→Always On。
4. 先不拍，观察超过此前自动退出时间，再单次机械触发，检查有效照片。等读出、Black Ref和重新准备完成后再拍。不要用预热触发代替冷启动首张验证。
5. 若又退回Original，先读同步诊断末尾的停止原因和阶段／字段／值，不要先重新开启或重启。

## 禁用与恢复

选择Original关闭；正常重启也回到Original。应用正常运行时可经原厂更新菜单回装保留的旧包；应用无法启动时的独立恢复通道未验证。本次未自动刷写、启动SDK或连接相机。

45组主机回归、61项工具检查通过；184对象双构建相同。读出、Black Ref与重新准备期间仍有忙窗口，持续LV与同一次完整机械曝光未实现。

[详细测试](../../docs/RELEASE_7.1.3.md) · [验证记录](../../docs/verification_7.1.3/README.md)

This software is based in part on the work of the Independent JPEG Group.
