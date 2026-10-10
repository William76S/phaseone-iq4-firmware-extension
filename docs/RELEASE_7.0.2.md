# IQ4 7.0.2 使用说明

日期 **2026-10-11**；机内身份 **P1Linux 7.00.2 / IQ 7.00.2 / System 9.00.2**。本版只替换 IQ4 Linux User 应用，包含7.0.1的冷启动JPEG回放修复。

安装、禁用和恢复见 [安装说明](../deploy/iq4_7.0.2/README.md)，身份见 [SHA256SUMS](../deploy/iq4_7.0.2/SHA256SUMS)。源码构建与主机检查已通过，本轮未连接设备，本版实机验收待完成。

## 拍后立即进入回放

此前拍后立即进入六宫格可能只留下IIQ，JPEG Only也受影响。回放占用原厂渲染资源时，4K渲染返回“稍后重试”；扩展误当永久失败清掉JPEG待办。

现在只在编码尚未收到RGB、JPEG尚未发布、所有JPEG任务的原厂source/output租用已释放、同一拍摄和目录身份仍匹配时，保留待办并由原厂后台定时任务重试。无需退出并重拍；长时间资源忙时JPEG可能延后保存。未知错误、开始编码后的失败、部分发布和身份变化不进入此重试，RAW保留。直到所有必需JPEG关闭并发布成功，JPEG Only才清理准确属于本次普通拍摄的临时RAW。

## 保存格式与模式

| 最终保存格式 | 原厂帧平均 / Dual EXP | 两张LV参考叠加 | 保存合成JPEG |
| --- | --- | --- | --- |
| IIQ Only | 可用 | 可用 | 强制关闭 |
| JPEG Only | 提示改用IIQ或IIQ+JPEG | 可用 | 可选择开启 |
| IIQ+JPEG | 可用 | 可用 | 可选择开启 |

以当前卡、SD策略和共享存储格式判断，适用于XQD、SD主存储和仅SD。原厂帧平均或Dual EXP页面已打开时，先退出再切JPEG Only；不能在设置弹窗下面保留RAW模式再改成JPEG Only。实际开始事件也会重新检查，覆盖先开模式、卡随后才就绪为JPEG Only的情况；只取消这次被拒绝的开始请求，原厂事件处理继续执行。提示跟随中文/英文，关闭后回到正常界面。Black Ref不受此限制，普通RAW算法、校正、位深、压缩和热保护保持原厂流程。

两张叠加的第一张完成后作为LV参考，第二张完成后结束一轮，第三张开始下一轮。IIQ Only只显示参考而不保存合成图；原厂回收RAW缓冲不会清掉已复制的参考。JPEG/Both下可开启保存4K合成DExxxxxx.JPG，普通原片仍按存储格式保存。切回JPEG/Both后自行重新开启合成保存，避免意外输出。

旧JPEG Export模式不能在JPEG/Both输出下用Off清空待保存队列；切换导出策略需等待当前拍摄和保存完成。保存格式应通过Storage Setup调整。

## 沿用功能

Ratio Mask的LV图标、长按比例/透明度、重启保存、放大与辅助线适配继续保留。原厂Dual EXP最高+5EV与快门上限、4K JPEG质量100、配对删除、764p/480p H.264 MP4录像、容量估算及中英文界面沿用现有实现。完整操作见 [7.0功能说明](RELEASE_7.0.md)；其中旧版本身份和验证记录不能识别本包。

JPEG冷启动补扫只处理当前DCIM照片目录，最多1024个候选，每批四次实际JPEG探测；卡忙/缺目录保留重试，缺卡等待原厂事件。不会扫描所有历史目录，XQD长期忙可能延迟SD。详见 [7.0.1回放修复](RELEASE_7.0.1.md)。

## 本版验证

[18组主机回归](verification_7.0.2/CURRENT_HOST_TESTS.json)覆盖配置、Dual EXP、存储、容量、本地化、辅助线、回放、RAW文件身份、两张叠加和输出门控。静态检查包括 [27处JPEG重试指令](verification_7.0.2/NATIVE_JPEG_RETRY.json)、[原厂模式派发](verification_7.0.2/NATIVE_MODE_COUPLING.json)和 [全部原指令窗口](verification_7.0.2/ORIGINAL_PIN_CHECK.json)。

macOS arm64同一源码根的两个新输出目录分别重编译167个对象，对象及User/FWP一致，见 [SOURCE_BUILD.json](verification_7.0.2/SOURCE_BUILD.json)。当前版本独立源码克隆、Linux和实机尚未验收；主机模拟不代表真实相机运行。

需要设备确认：拍后立即六宫格的JPEG保存/失败RAW保留，JPEG Only两类RAW模式提示，IIQ Only参考叠加与合成关闭，三种格式/双卡策略、重启回放和Black Ref。更大JPEG、LUT、无卡Capture One JPEG、1080p60内录、视频回放和独立应用启动失败恢复仍未提供。完整限制见 [KNOWN_ISSUES.md](KNOWN_ISSUES.md)。
