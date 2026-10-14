# IQ4 7.1.4

2026-10-14 · P1Linux/IQ **7.01.4** · System **9.01.4**。

[IQ4_7.1.4.fwp](IQ4_7.1.4.fwp)，14,658,780字节。SHA-256：`d3cd46dcd8c410cfcf6ce1e9b899e9e8bc5d3af4c79a41f649aee31c5d3fe921`。

修正切回 Original 后旧待命事务可能残留的清理缺陷，并隐藏 Always On 等待机械同步时反复累加的快门秒数。实际曝光、延迟拍摄、Black Ref 和原厂 RAW 流程保留。尚未实机验证；Original 的全部现场异常是否同因仍待确认。XQD格式化按用户要求暂缓。

## 安装与确认

1. 保留当前可用固件、匹配原厂包、照片和XFSystem.set，保持稳定供电；可用`shasum -a 256 -c SHA256SUMS`校验。
2. 将FWP放入卡根目录，通过原厂更新菜单安装，重启核对 **7.01.4**。基线仍为XFSystem8.02.0／P1Linux6.03.21，仅替换User；未移植8.03.3。
3. 先在Original确认后背快门准备后机械同步的原版流程，再测试Always On等待无持续秒数、机械出片，最后切回Original。详见[步骤](../../docs/RELEASE_7.1.4.md)。

## 禁用与恢复

选择Original停止自动待命，正常重启也回到Original。应用正常运行时可回装保留的旧包；启动失败时独立恢复通道未验证。本次未自动刷写或连接相机。

185对象双构建一致，46组主机、61项工具检查通过；[验证记录](../../docs/verification_7.1.4/README.md)。持续LV与同次机械曝光未实现，读出、Black Ref和再次准备仍有忙窗口。

This software is based in part on the work of the Independent JPEG Group.
