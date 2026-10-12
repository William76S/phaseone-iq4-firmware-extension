# 当前状态

**2026-10-12 · 7.0.25**，P1Linux/IQ **7.00.25**，System **9.00.25**。

修正Dual EXP第二帧错误的1秒上限。此前扩展将原厂负长曝光刻度截为0，错误地要求初始时间×EXP倍率≤1秒；本版保留原厂负刻度与长曝光边界。初始帧继续服从原厂快门／读出条件，+5EV为32倍，长帧使用原厂量化和采集服务。RAW、融合、Black Ref及保护代码未改。

| 层级 | 结果 |
| --- | --- |
| 主机 | 34组检查通过，Dual EXP含141项；旧源码在新回归中确定失败；57项工具检查通过。 |
| 构建 | 两次各174对象、101 hooks；逐对象/User/FWP一致，原件窗口保持严格核对。 |
| 安装物 | [IQ4_7.0.25.fwp](deploy/iq4_7.0.25/IQ4_7.0.25.fwp)，14512923字节；SHA `4983ca6acdf24ff74171493e3ff0f62c0952c1206c6cf4a493d9a345aa834230`。 |
| 设备 | 本版未连接、写入或验收相机；需确认较慢初始帧下+3/+5EV、IIQ保存、普通拍摄与关机。 |

用户已确认7.0.24解决此前JPEG未拉正的问题，[反馈](docs/verification_7.0.24/DEVICE_USER_REPORT.json)保留其版本含义。4K／24MP生产尺寸保持，8K已撤回；过期的8K自动续跑已停用。当前功能与完整兼容性边界见README和KNOWN_ISSUES。

外部机械快门持续待命已完成[第一轮只读研究](analysis/firmware/external_shutter_ready_94/README.md)：确认原厂电源／准备调度和同步等待结构，BlackControl由黑参考设置派生；完整持续armed、取消与实际同步采集尚未证明。本轮没有新增固件功能，7.0.25安装物不变。

[版本说明](docs/RELEASE_7.0.25.md) · [验证](docs/verification_7.0.25/README.md) · [安装与恢复](deploy/iq4_7.0.25/README.md)
