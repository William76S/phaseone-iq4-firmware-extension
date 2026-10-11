# IQ4 7.0.12 安装、禁用与恢复

日期 **2026-10-12**；P1Linux/IQ **7.00.12**、System **9.00.12**。只替换IQ4 Linux User应用。

| 产物 | 身份 |
| --- | --- |
| 安装文件 | [IQ4_7.0.12.fwp](IQ4_7.0.12.fwp) |
| 大小 | 14,422,931字节 |
| SHA-256 | `0f79e93a563cd9c2507a3294b8c3d65334a0275d40a3ec8dd629321b703e8f0d` |
| User大小 | 14,421,856字节 |
| User SHA-256 | `74193065393ab7d9337cfb7145ddd81f464736e171f7ecf504f04d591d2dc337` |

新增Manual／手动白平衡：原Custom3槽、当前模式K图标，色温2500–10000 K/100 K，色调−30～+30/1，草稿编辑后点应用。LV左侧WB与IQ Settings WB使用同一参数后端。保留JPEG冷回放／模式提示修复与4K/24MP等既有功能。两完整构建174对象／94hooks，29主机组、57工具测试、984原件pin窗口通过；**未实机安装或验收本版**。[发布说明](../../docs/RELEASE_7.0.12.md) · [验证](../../docs/verification_7.0.12/README.md)

## 卡载与确认

1. 保留当前可用包和匹配原厂包，用原厂Save/Restore System Setup保存并复制自己的XFSystem.set，记录原WB模式和Custom3，并备份卡内照片。在本目录用macOS `shasum -a 256 -c SHA256SUMS` 或Linux `sha256sum -c SHA256SUMS`核对。
2. 按原厂卡载升级流程选择本包并保持供电；启动后核对版本／日期，等待存储卡就绪。
3. 从LV左侧WB入口或IQ Settings→White Balance打开原WB设置页，进入与WB模式选择控件并列的Manual／手动子页。模式列表中的Manual只选择原Custom3，不自动打开数值页。
4. 先只编辑色温／色调后退出，确认未自动应用；进入子页点应用，等待“正在应用”结束。“已应用”只表示当前/C3 RAM读回，不证明存储确认。不可用或应用失败时保留状态，不反复重试绕过检查。
5. 固定光源检查LV、4K/24MP JPEG、新拍IIQ拍摄白平衡、自动/预设/Custom1/2互切。保存完成后正常关机重启确认选中模式及实际WB保存。
6. 回归原有冷启动JPEG/合成图回放、中英文限制提示、Dual EXP、Black Ref、双卡、叠加、遮罩、录像和正常关机。[完整验收顺序](../../docs/features/manual-white-balance.md#安装后的验收顺序)

第一次WB写入之前，扩展必须完成只创建一次的原模式/current/C3私有快照。有效原件永不覆盖；真实目录/UBIFS/inode与sync失败则不写设置。该快照不是已验证的设备恢复功能，不应删除或修改来绕过失败。

## 禁用与回装

通过原厂WB模式列表选择自动、任意预设、Custom1或Custom2即可停用手动WB。选仅IIQ停止新JPEG输出，JPEG尺寸切回4K停用24MP。无需重置安全码或删除配置。

正常启动后可通过原厂菜单回装保留的[7.0.11包](../iq4_7.0.11/README.md)。**回装旧固件不会自动撤销已经保存的WB参数**；用自己的原厂XFSystem.set恢复设置，并验证原模式/current/C3。保留设备上的私有首次快照供后续精确核对/恢复，不上传公开仓库。本轮没有设备设置恢复或回装验证。

回装7.0.8或更旧版本前先成功保存4K，因为旧程序不接受24MP值2。正常菜单回装只适用于应用可启动；原厂更新操作marker所在擦除块，完整前像与User无法启动时的独立恢复仍未验证。

不替换内核、FPGA、XF／XT机身，不修改校准、密钥或安全码；XF所有控制未验收。原厂输入、设备备份和私人照片不随包发布。This software is based in part on the work of the Independent JPEG Group.
