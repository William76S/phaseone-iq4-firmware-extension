# IQ4 7.0.11 安装、禁用与恢复

日期 **2026-10-12**；P1Linux/IQ **7.00.11**、System **9.00.11**。只替换IQ4 Linux User应用。

| 产物 | 身份 |
| --- | --- |
| 安装文件 | [IQ4_7.0.11.fwp](IQ4_7.0.11.fwp) |
| 大小 | 14,395,739字节 |
| SHA-256 | `4cb7ba651109a996bba006b13cba68f19c8c4f5bbb552b8ebdf46aa63a6c3cda` |
| User大小 | 14,394,664字节 |
| User SHA-256 | `d5e7e20f7986135f8c7ba4578fa974995315002388d1baa92f91000de52e3cc0` |

修复独立普通JPEG／DE合成图的冷启动回放目录扫描，以及JPEG Only限制提示的换行、位置与确认键。4K／24MP、质量100、计时页、存储路由和原厂RAW处理保持。双构建170对象／88hooks、25主机组和57工具测试通过；**重启回放与实际文字显示尚未实机验收**。[发布说明](../../docs/RELEASE_7.0.11.md) · [验证](../../docs/verification_7.0.11/README.md)

## 卡载与确认

1. 保留当前可用包和匹配原厂包，保存并复制自己的XFSystem.set，备份卡内照片。在本目录用macOS `shasum -a 256 -c SHA256SUMS` 或Linux `sha256sum -c SHA256SUMS`核对。
2. 按原厂卡载升级流程选择本包并保持供电；启动后核对版本／日期，等待存储卡就绪。
3. 检查当前照片目录内升级前已有的JPEG Only照片与DExxxxxx.JPG是否回到图库。补扫分批运行，卡忙时保留重试；不扫描所有历史照片文件夹。
4. 用JPEG Only新拍一张，等待保存结束，正常关机再开机并检查回放。确认卡上原文件仍在。
5. JPEG Only下尝试原厂Dual EXP／帧平均，中英文提示应完整居中，确认键关闭；切回IIQ／IIQ+JPEG后原厂模式仍可用。

4K／24MP连续保存、双卡和Black Ref仍需实机检查，功能范围见[JPEG说明](../../docs/features/jpeg-8k.md)。24MP测量使用[JPEG耗时步骤](../../docs/JPEG_8K_TIMING.md)，不把本版主机检查当设备速度证明。

## 禁用与回装

等所有保存完成后，按卡策略选择仅IIQ即可停止新JPEG输出；JPEG尺寸切回4K可停用24MP处理。无需删除配置或重置安全码。

本版没有改变7.0.10的配置格式；正常启动后可按原厂菜单回装保留的[7.0.10包](../iq4_7.0.10/README.md)。回装7.0.8或更旧版本前先成功保存4K选择，因为旧程序不接受24MP值2。按需恢复自己的XFSystem.set。

正常菜单回装只适用于应用可启动；原厂更新会操作marker所在擦除块，完整前像与User无法启动时的独立恢复仍未验证。本轮没有设备安装或回装验证。

不替换内核、FPGA、XF／XT机身，不修改校准、密钥或安全码；XF所有控制未验收。原厂输入、设备备份和私人照片不随包发布。This software is based in part on the work of the Independent JPEG Group.
