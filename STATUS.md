# 当前状态

**2026-10-12 · 7.0.11**，P1Linux/IQ **7.00.11**，System **9.00.11**。本版修复JPEG Only／合成JPEG重启后没有回放记录，以及JPEG Only模式限制提示文字截断、位置错误。安装物已生成，本轮未连接相机；冷启动回放和实际字体显示待设备确认。

回放根因已经静态定位，并用真实临时目录复现：原厂FindFirst需要目录路径，旧代码追加`/*.*`后被原样stat，无法找到目录。旧主机替身错误接受通配符，掩盖了问题。本版直接传原厂当前目录、核对真实搜索句柄，只比较目录字符串至NUL；打不开时完整清理并重试。仍限当前DCIM文件夹、1024个候选、每批4个，不重建或改写RAW记录。

提示复用原厂800×480逻辑画布及控件，重新居中说明和128×128确认键，英文三行／中文两行，隐藏无意义的`#000`。原厂模式限制、关闭事件、文字所有权与Black Ref分派保留。

| 层级 | 本版结果 |
| --- | --- |
| 静态 | 冷扫8个原件窗口、6调用目标、4动态符号身份通过；提示62个原件窗口通过，其中7个新增布局窗口／1468字节。实际连接User的883个pin窗口检查通过。 |
| 主机 | 25正式组、57工具测试PASS；含34冷扫场景及旧代码确定性失败对照、54存储／模式组合、提示布局／中英文／重复提示关闭。卡、原厂图库和图像服务仍有明确替身，未执行原厂RAW像素算法。 |
| 构建 | 开发／默认两次完整源码重编译170对象／88hooks，各7检查PASS；逐对象、User、FWP相同。同一macOS源码根两新输出，非独立克隆或Linux证明。 |
| 安装物 | [IQ4_7.0.11.fwp](deploy/iq4_7.0.11/IQ4_7.0.11.fwp)，14395739B，SHA `4cb7ba651109a996bba006b13cba68f19c8c4f5bbb552b8ebdf46aa63a6c3cda`；User14394664B，SHA `d5e7e20f7986135f8c7ba4578fa974995315002388d1baa92f91000de52e3cc0`。 |
| 实机／持久验收 | 尚无7.0.11安装、重启回放、提示显示或恢复验收。7.0.9用户报告24MP成功／9781ms只属于[前版反馈](docs/verification_7.0.9/DEVICE_TIMING_USER_REPORT.json)。 |

保留4K／24MP、JPEG质量100、24MP像素搬运优化及13行JPEG耗时。151MP输入的24MP目标5660×4245，一次完整ROI；Sensor+与历史IIQ重新加载不支持24MP。RAW解码、位深、校准、Black Ref、像素处理和压缩保留；JPEG Only必须全部必要JPEG成功关闭发布后才清理准确普通RAW，失败保RAW。XQD／SD路由、配对删除、叠加、遮罩／辅助线、Dual EXP与764p／480p录像继续保留。

安装后先检查升级前已有JPEG Only和DExxxxxx.JPG能否在卡就绪后回放，再测试新拍JPEG正常关机重启。JPEG Only下分别用中文／英文进入Dual EXP或帧平均，确认完整提示和关闭；切回IIQ／IIQ+JPEG应可用原厂模式。[详细步骤](docs/RELEASE_7.0.11.md)

白平衡仅有[静态接入研究](docs/features/manual-white-balance.md)，本版未添加。全尺寸JPEG、LUT、Capture One双文件／无卡JPEG、1080p60内录、硬件编码、视频回放、XF所有快门未完成或未验收；XQD慢Ready原因未查实，User启动失败的独立恢复未验证。本轮未测动态范围或Black Ref实拍。

[发布说明](docs/RELEASE_7.0.11.md) · [安装与恢复](deploy/iq4_7.0.11/README.md) · [验证](docs/verification_7.0.11/README.md) · [能力](evidence/CAPABILITIES.json) · [交接](HANDOFF.md)
