# IQ4 7.6.5 · 连续JPEG保存收尾修复

2026-11-04。P1Linux/IQ **7.06.5**，System **9.06.5**。

GitHub发布于2026-11-22，安装包保持原构建字节和日期。[下载固件](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5.fwp) · [固件与许可完整包](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5_bundle.zip) · [完整更新日志](CHANGELOG.md)。

修复一处会让后续JPEG永久停止的任务收尾竞态：新拍摄短暂占用收据锁时，旧代码把锁忙当成未知错误并进入Hold。现在保留当前照片及已发布结果，由原串行JPEG工作线程稍后完成收尾，再处理下一张。

- 已保存的JPEG不会重复编码、重复写卡。
- 4K/24MP、IIQ+JPEG和JPEG Only继续采用同一保存策略；JPEG Only延迟收尾不会重复清理RAW。
- 真正写卡/所有权不确定继续保RAW并停止相关操作，不伪造完成或清空保存计数。
- 保留LUT、光晕、颗粒及其原有参数快照；本次不改效果算法、RAW、Black Ref或原厂渲染参数。

用户现场为单XQD、24MP、IIQ+JPEG，开启LUT/光晕/颗粒。此配置已加入主机顺序保存/锁竞争测试；旧代码在相同测试下失败。87组387次主机用例、61工具检查、两次完整源码构建通过。只改变两个编译对象，其余208对象一致。

本版尚未实机验收，未取得现场日志，不能断言这是该次卡住的唯一原因。请优先用同一配置确认连续拍摄后JPEG可以全部保存、正常关机。历史已缺失JPEG不会由本补丁自动重新显影。

[固件](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5.fwp) · [验证](verification_7.6.5/README.md) · [原因与实现](../analysis/firmware/jpeg_retirement_154/README.md)

## English

Fixes receipt-lock contention being mistaken for a permanent JPEG worker failure during capture bursts. The serial worker now retains the completed photo context and retries only finalization. It neither re-encodes/re-publishes JPEGs nor repeats RAW deletion. Real uncertain cleanup remains blocked with RAW retained. Host regressions passed; physical-camera confirmation remains pending.
