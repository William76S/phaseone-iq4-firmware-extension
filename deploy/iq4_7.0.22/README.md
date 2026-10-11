# IQ4 7.0.22 安装与恢复

2026-10-12 · P1Linux/IQ **7.00.22** · System **9.00.22**。

- [IQ4_7.0.22.fwp](IQ4_7.0.22.fwp)，14510771字节。
- SHA-256：`4943c4d2d894d14b6ed9a6ce6c8a98493f7b3dc4eddbdfb52811c563d142ee4b`。
- 仅替换IQ4 Linux User应用。

长按LV左侧建筑图标，进入镜头焦距，可在100mm和110mm之间找到105mm。本版仍只画辅助框，不会拉正LV或保存照片。[说明](../../docs/RELEASE_7.0.22.md) · [验证](../../docs/verification_7.0.22/README.md)

## 安装

保留自己的照片、XFSystem.set、可用旧包和匹配原厂包；在本目录运行`shasum -a 256 -c SHA256SUMS`。按原厂卡载更新流程安装，保持稳定供电，重启核对版本与日期。安装后检查105mm显示与选中，以及原有左侧短按/长按和Auto标尺布局。

## 禁用和恢复

短按关闭透视辅助，或正常重启；焦距及开关仅在当前开机有效。本版没有配置格式迁移。应用正常启动时可按原厂流程回装保留的7.0.21，该版缺105mm。更旧版本的配置兼容注意事项见[7.0.21恢复说明](../iq4_7.0.21/README.md)。

正常菜单回装不代表启动失败时可独立恢复；marker擦除块完整前像及失败User恢复仍未验证。本轮未连接或写入相机，也不修改内核、FPGA、机身、校准、密钥或安全码。

This software is based in part on the work of the Independent JPEG Group.
