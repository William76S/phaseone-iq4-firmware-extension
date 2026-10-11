# 当前状态

**2026-10-12 · 7.0.9**，P1Linux/IQ **7.00.9**，System **9.00.9**。已实现并构建新24MP JPEG候选；用户已报告实机能跑，总计9.781秒。agent未连接相机，完整验收仍待完成。

本版接原厂≤0.5的小倍率处理分支：151MP的14204×10652输入→倍率约0.39848→5660×4245，单次完整RAW ROI。普通新拍缓存、独立RGB/mono缓冲、原厂矩形转换和完成生命周期都有检查。失败保留RAW，不退回8K16块或放大4K冒充新分支。

原厂consumer完成时会把矩形反算为14204×10653，与提交输入不同；成功校验分开处理，异常结果仍拦截到完整consumer退出，防止提前通知。普通JPEG辅助plane参数为0，已知小倍率工作集有容量依据；实际graph border与峰值仍未知，原厂OOM检测与实际view边界保留。

| 层级 | 本版结果 |
| --- | --- |
| 静态 | 24MP分支61指令/15窗/1704B通过；16个既有连接点/123窗/15836B、114资源检查通过；3计时桥实际AArch64对象/连接后ABI通过。 |
| 主机 | 23正式组、57工具测试PASS。新增一次小倍率ROI、非整数完成矩形、4种旋转、容量阈值、OOM、失败发布fence、超时晚到；11个24MP保存/路由/保RAW场景，配置v1旧值与新值、三桶容量和DE独立4K。原厂pixel算法未执行。 |
| 构建 | 两次完整源码重编译170对象/86hooks，各7检查PASS；所有对象/User/FWP相同。同一macOS根两新输出，非独立克隆或Linux证明。 |
| 安装物 | [IQ4_7.0.9.fwp](deploy/iq4_7.0.9/IQ4_7.0.9.fwp)，14327620B，SHA `369bb5be8935c3efcff6363b5e84c173ec2392898a15da1bda67660fcfdb5954`；User14326552B，SHA `3bcf2191b09a81b4320a4d6b5028a5edfc5bdb72b9837fea94736edbd01b33ec`。 |
| 用户实机反馈／持久验收 | 用户报告24MP能跑；总计9781ms、渲染6467ms、RAW处理3843ms、编码2091ms、写卡156ms。版本由7.0.9交付关联，未独立读身份/原文件。完整图像、连续保存、旋转、回放、失败与关机仍待确认。[原读数](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json) |

后续核对建议IIQ16EX、IIQ+JPEG、JPEG尺寸2400万像素、关闭保存叠加合成，新拍一张。成功目标5660×4245、JPEG耗时来源24MP与1块。请实际读卡检查完整图像，计时页完成不证明像素正确。[步骤](docs/RELEASE_7.0.9.md)

4K/8K、100质量、XQD/SD策略与配对删除保留。JPEG Only失败不删除RAW；DE合成固定4K，一轮不切尺寸。24MP只准入源长边≥11320，Sensor+拒绝；历史IIQ文件重新加载未接通。JPEG耗时显示最后8K/24MP任务的冻结来源，4K不覆盖，重启清空。

历史8K用户反馈图像已正确，并在7.0.8交付后抄录43936ms总计/25992ms RAW处理/16块；设备版本hash及新原图未独立读回。这不是本版24MP速度结果。[原读数](docs/verification_7.0.8/DEVICE_TIMING_USER_REPORT.json)

RAW位深、校准、黑参考、压缩与热保护算法保留；本轮无动态范围/Black Ref实拍。全尺寸JPEG、LUT、Capture One双文件/无卡JPEG、1080p60内录、硬件编码、视频回放、XF所有快门未完成或未验收。XQD慢Ready原因未查实，User启动失败的独立恢复未验证。

[发布说明](docs/RELEASE_7.0.9.md) · [安装与恢复](deploy/iq4_7.0.9/README.md) · [验证](docs/verification_7.0.9/README.md) · [能力](evidence/CAPABILITIES.json) · [交接](HANDOFF.md)
