# 当前状态

更新日期：**2026-10-11**。当前修订：**7.0.1**；P1Linux/IQ **7.00.1**、System **9.00.1**。

| 项目 | 当前结果 |
| --- | --- |
| 当前源码与安装物 | 7.0.1 安装包已生成，14,238,100 字节；身份见 [SHA256SUMS](deploy/iq4_7.0.1/SHA256SUMS)，构建/测试汇总见 [FINAL_VERIFICATION.json](deploy/iq4_7.0.1/FINAL_VERIFICATION.json)。未连接设备，机内冷启动验收待完成。 |
| 回放恢复 | 用户确认卡上 JPEG 与 DE 合成文件仍在、重启后回放列表消失；静态确认原厂扫描依赖同名 IIQ，一次启动补扫可能漏登记，存储路由重扫也会清 JPEG 回放标记。7.0.1 在绑定成功后由原厂 JPEG 工作线程空闲补扫当前 DCIM 照片目录，并在路由重扫后请求重新登记；卡忙/缺目录保留重试，缺卡等待原厂事件。本版实机验证待完成。 |
| 7.0.1 源码构建 | macOS arm64 同一源码目录的两个全新输出目录分别完成开发与默认构建，均重编译全部 166 个对象；逐对象、User 和 FWP 一致，见 [SOURCE_BUILD.json](docs/verification_7.0.1/SOURCE_BUILD.json)。本版独立源码克隆复现未验证。 |
| 本版主机与静态检查 | [13 组主机回归](docs/verification_7.0.1/CURRENT_HOST_TESTS.json)全部通过，含 30 个冷启动图库、20 个删除身份、15 个同次开机回放和 20 个工作线程等待/发布场景，以及 768 个 Black Ref 分类；[16 处 JPEG 原厂指令](docs/verification_7.0.1/NATIVE_JPEG_SCAN.json)核对与[全包原指令检查](docs/verification_7.0.1/ORIGINAL_PIN_CHECK.json)通过。模拟端口不能替代实机结果。 |
| 容量显示与中文/标题 | 7.0 已完成静态和主机检查；7.0.1 设备回归待完成。 |
| 比例遮罩、JPEG、Dual EXP、叠加与录像 | 此前版本已有实际 IQ4 成功反馈；7.0.1 组合回归仍需测试。 |
| RAW 与 Black Ref | 新功能与原厂处理边界经过源码/字节和主机审查；动态范围及本版 Black Ref 实拍未完成。 |
| 7.0 历史独立构建 | 7.0 源码构建修订的 166 个对象从源码重编译，链接、异常展开和完整性检查通过；User 仅在扩展校验区域内有 59 字节变化。macOS arm64 三个目录（含普通 Git 克隆）逐对象、User 和 FWP 完全匹配；这是 7.0 的历史结果，不能替代 7.0.1 复现。 |
| 资料清理 | 个人路径、旧产物、无效试验资料和旧 Git 历史已清理；7.0 历史发布与验证记录保留。历史尝试已整理成独立研究记录；持有清理前历史的克隆应重新获取。 |

当前只提供原厂 **4K JPEG** 和 **764p/480p H.264 MP4**。更大 JPEG、1080p60 内录、LUT 和无卡 Capture One JPEG 未提供。XQD 开机 Ready 较慢的原因尚未查实。

补扫只处理当前 DCIM 照片目录，候选与分批上限见 `docs/RELEASE_7.0.1.md`。XQD 长时间忙可能延迟 SD 补扫，当前未保证双卡补扫的公平调度。

功能使用见 `README.md` 和 `docs/RELEASE_7.0.1.md`。源码构建见 `BUILD.md`，开发入口见 `docs/DEVELOPMENT.md`，研究取舍见 `docs/RESEARCH_HISTORY.md`，设备与恢复限制见 `docs/KNOWN_ISSUES.md`。
