# IQ4 7.0.10 安装、禁用与恢复

日期 **2026-10-12**；P1Linux/IQ **7.00.10**、System **9.00.10**。只替换IQ4 Linux User应用。

| 产物 | 身份 |
| --- | --- |
| 安装文件 | [IQ4_7.0.10.fwp](IQ4_7.0.10.fwp) |
| 大小 | 14,393,579字节 |
| SHA-256 | `f7be85f7d3443acc133bab38180def0e3bc2543327c1f2cd59194da60c6f1940` |
| User大小 | 14,392,504字节 |
| User SHA-256 | `b6c095f2dc759ac2d4c0bca6f4bf568789efe20e5702e191524c949b417e1696` |

保留4K与24MP，移除8K并优化24MP缓冲交接与格式转换；两种尺寸均可读耗时。质量100、RAW处理、XQD/SD策略和JPEG Only失败保RAW保留。开发/默认双构建170对象/88hooks逐对象/User/FWP一致，25主机组与57工具测试通过；**本版图像、速度和持续保存尚未实机验收**。[发布说明](../../docs/RELEASE_7.0.10.md) · [精确构建](FINAL_VERIFICATION.json)

## 卡载与测试

1. 保留当前可用安装包和匹配原厂包，保存并复制自己的XFSystem.set，备份卡内照片。在本目录用macOS `shasum -a 256 -c SHA256SUMS` 或Linux `sha256sum -c SHA256SUMS` 核对。
2. 按原厂卡载升级流程选择本包并保持供电；启动后核对版本与日期，等待卡Ready。
3. 首次选IIQ+JPEG、IIQ16 Large EX、JPEG质量100，关闭叠加的保存合成，分别选择4K和24MP正常新拍。
4. 保存后读JPEG状态与JPEG耗时。来源应对应当前测量，新增“RGB/灰度转换”包含在渲染中，不能重复相加。[记录表](../../docs/JPEG_8K_TIMING.md)
5. 读卡确认完整画面、颜色、方向与RAW仍在；151MP的24MP目标5660×4245。检查回放、连续保存与正常关机。Sensor+、历史IIQ加载仍不支持24MP，失败保留RAW。

## 禁用与回装

等保存完成后将JPEG尺寸切回4K，即禁用24MP新处理；停止JPEG时按卡策略选择仅IIQ。不要删除配置或重置安全码来回滚。

回装7.0.9可继续识别配置0/2。回装7.0.8或更旧版本前先保存4K选择；旧程序不接受choice2。正常启动可通过原厂菜单回装准确保存的[7.0.9包](../iq4_7.0.9/README.md)；完全4K冻结基线见[7.0.2](../iq4_7.0.2/README.md)。按需恢复自己的XFSystem.set。

正常菜单回装仅适用于应用可启动；原厂升级会操作marker所在擦除块，完整前像与应用启动失败时的独立恢复仍未验证。本轮未安装设备或验证回装。

不替换内核、FPGA、XF/XT机身，不提供校准/密钥/安全码重置；XF所有控制未验收。原厂输入、设备备份、私人照片不随包发布，第三方许可保留。This software is based in part on the work of the Independent JPEG Group.
