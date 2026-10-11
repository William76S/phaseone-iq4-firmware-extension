# IQ4 7.0.5 安装、禁用与恢复

日期 **2026-10-11**。本包只替换IQ4 Linux User应用，机内身份为 **P1Linux 7.00.5 / IQ 7.00.5 / System 9.00.5**，不替换内核、FPGA或XF/XT机身组件。

| 产物 | 身份 |
| --- | --- |
| 文件 | [IQ4_7.0.5.fwp](IQ4_7.0.5.fwp) |
| 大小 | 14,324,100字节 |
| SHA-256 | `7220a72aea10cbeb73694d3cf6c0f77fffdd7bc15b93cc0248891170434ba72e` |
| User SHA-256 | `f06e8ede0b93b3ea620ce358c66063a78d92b10437dcbf3b3a591594c1d2a86e` |

修正8K JPEG候选的照片ID、原厂完整矩形和Request/Settings坐标顺序；保留4K和原有功能。170对象全源码开发/默认构建产物一致，23组主机回归通过；本轮未连接设备，8K渲染/画质/写卡/回放/连续拍摄/关机待实机验收。[FINAL_VERIFICATION.json](FINAL_VERIFICATION.json)记录精确身份，[使用说明](../../docs/RELEASE_7.0.5.md)说明操作和验收边界。

## 卡载升级

1. 保留当前可用固件与匹配原厂包，保存并复制 `XFSystem.set`，备份卡内照片。校验本包：macOS用 `shasum -a 256 -c SHA256SUMS`，Linux用 `sha256sum -c SHA256SUMS`。
2. 稳定供电，按相机原厂存储卡升级流程选择本包；升级期间不要断电或移除卡。
3. 正常启动后核对版本和日期，等卡Ready。在存储设置→JPEG尺寸选择8K，先用IIQ+JPEG和完整RAW新拍一张；本版Sensor+和历史IIQ重新加载不支持8K。
4. 读卡确认真实长边7680，并检查拼接边界、保存耗时、RAW保留、回放和正常关机。两张叠加合成仍为4K，一轮中不要切尺寸。

**恢复边界仍未解决：**已知正常启动时可用原厂更新菜单回装，不等于应用无法启动时也有独立恢复。User更新涉及原厂升级标记所在擦除块，其对应完整原始备份与独立失败恢复尚未验证；本版也没有设备回装证据。没有对应原件或不能接受该恢复边界时，暂停实际设备写入，保留候选进行主机研究。

## 禁用与回装

保存结束后，JPEG尺寸改回4K并确认勾选即可禁用8K。XQD/当前主存储选仅IIQ关闭JPEG保存。停止录像并等待文件收尾；Ratio Mask、Video与Double Exposure图标蓝点熄灭表示关闭。

此前4K冻结基线为 **7.0.2**，P1Linux/IQ7.00.2、System9.00.2；FWP SHA-256 `76aed35ec5b261d4360f318455de4a219f3b8bda0eb84c75800e771cf1009d75`。正常启动时可通过原厂升级菜单回装保留的匹配包，再按需要恢复XFSystem.set。新版尺寸配置独立于旧版，旧版不读取它；不要通过删除配置或安全码重置进行普通回滚。步骤见[7.0.2安装说明](../iq4_7.0.2/README.md)。

不提供安全码、校准或密钥重置。XF机身固件未包含，不能声称全部XF实体快门/UI适配已验证。源码构建见[BUILD.md](../../BUILD.md)，本版两个新输出目录并非独立Git克隆验证；Linux与设备验收单独进行。

This software is based in part on the work of the Independent JPEG Group. 保留OpenH264、libjpeg-turbo/IJG的第三方许可原文；原厂输入、私人照片和设备备份不公开。
