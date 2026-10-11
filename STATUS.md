# 当前状态

**2026-10-12 · 7.0.10**，P1Linux/IQ **7.00.10**，System **9.00.10**。已删除8K生产菜单与分块渲染路径，只保留4K、24MP，并完成24MP复制优化及两种尺寸的计时接线。安装物已生成；本轮未连接相机，新版实际速度和图像仍待用户测试。

24MP仍使用原厂≤0.5的小倍率分支：完整151MP RAW输入14204×10652→约0.39848→5660×4245，一次完整ROI。新增有边界检查的NEON RGB转换与mono行复制；横向不再复制整幅RGB，而是在完整consumer退出后交换两块独立缓冲的像素指针。旋转使用分块字节复制。原厂RAW解码、校准、Black Ref、处理参数和JPEG质量100不变。

| 层级 | 本版结果 |
| --- | --- |
| 静态 | 18个JPEG连接点、131窗口/16732B通过；24MP分支61指令、资源114检查；packing69指令/9窗/1092B。实际连接产物的2个复制BL与NEON通道选择通过，3计时桥的AArch64对象与连接后ABI通过。 |
| 主机 | 25正式组、57工具测试PASS。覆盖配置0/2与旧1备份迁移、源region与stride、像素独立对照、复制错误拒绝、四种旋转、完成fence、超时晚到、4K请求身份/padding/异常/晚serial、卡路由、JPEG Only失败保RAW、Black Ref分类和DE独立4K。原厂像素算法未在主机执行。 |
| 构建 | 开发/默认两次完整源码重编译170对象/88hooks，各7检查PASS；逐对象/User/FWP相同。同一macOS根两新输出，非独立克隆或Linux证明。 |
| 安装物 | [IQ4_7.0.10.fwp](deploy/iq4_7.0.10/IQ4_7.0.10.fwp)，14393579B，SHA `f7be85f7d3443acc133bab38180def0e3bc2543327c1f2cd59194da60c6f1940`；User14392504B，SHA `b6c095f2dc759ac2d4c0bca6f4bf568789efe20e5702e191524c949b417e1696`。 |
| 实机／持久验收 | 7.0.10尚未实机安装或计时。前版7.0.9用户报告24MP成功、总计9781ms；这是之前的基线，不是本版加速结果。[原读数](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json) |

JPEG耗时页保留13项，新增“RGB/灰度转换”。最后一次新拍4K或24MP的来源与读数保存在RAM，切换菜单不会改名，重启清空。解码、缓存、RAW处理、转换都包含在渲染请求中，不能重复相加。4K只是只读观测原厂请求和复制，没有换用24MP处理。

旧有效8K配置在读取时归一为4K，开机不写配置；下一次成功保存0/2会备份原件。24MP选择2继续有效。XQD/SD策略、配对删除、冷启动JPEG回放与JPEG Only成功后清理准确普通RAW保留；失败不删RAW。DE合成仍固定4K，一轮不切尺寸。24MP源长边≥11320，Sensor+与历史IIQ文件重新加载不支持。

先用IIQ16EX、IIQ+JPEG、关闭叠加的保存合成，分别测4K与24MP，读卡检查完整画面与方向，再记录总计、渲染、转换、拼接、编码和写卡。[测量步骤](docs/JPEG_8K_TIMING.md)

本轮无动态范围/Black Ref实拍。全尺寸JPEG、LUT、Capture One双文件/无卡JPEG、1080p60内录、硬件编码、视频回放、XF所有快门未完成或未验收。XQD慢Ready原因未查实，User启动失败的独立恢复未验证。

[发布说明](docs/RELEASE_7.0.10.md) · [安装与恢复](deploy/iq4_7.0.10/README.md) · [验证](docs/verification_7.0.10/README.md) · [能力](evidence/CAPABILITIES.json) · [交接](HANDOFF.md)

2026-10-12新增手动色温／色调白平衡接入研究：已找到原厂 Kelvin/tint 转换、传感器色温表和 C1/C2/C3 参数后端。当前仅静态定位，未改生产源码或 7.0.10 安装物；菜单、保存、LV/JPEG 同步和设备效果未实现或验收。[接入范围](docs/features/manual-white-balance.md)
