# IQ4 7.0.12 静态与主机验证

日期2026-10-12。新增Manual白平衡已连接进安装物；本轮没有设备访问、安装、拍摄或重启验证。

| 验证 | 实际结果 |
| --- | --- |
| 完整源码构建 | [SOURCE_BUILD.json](SOURCE_BUILD.json)：开发／默认两输出，174对象逐一重编译且相同；User/FWP相同。 |
| 连接与包装 | [CHECKS.json](CHECKS.json)：7项PASS；94hooks；[原字节](ORIGINAL_PIN_CHECK.json)984窗口PASS；完整unwind/loader检查。 |
| 正式主机 | [CURRENT_HOST_TESTS.json](CURRENT_HOST_TESTS.json)：29组PASS；含转换、异步后端、UI与原件备份。 |
| 构建工具 | [TOOLS_TESTS.json](TOOLS_TESTS.json)：57测试PASS，绑定最终manifest及工具源码。 |
| 后端原件合同 | [MANUAL_WB_BACKEND.json](MANUAL_WB_BACKEND.json)：3构造hook、52原厂窗口、29转换指令pins；delayed回调、读回、备份拒绝、回滚与未知状态fixture。 |
| 转换 | [MANUAL_WB_CONVERSION.json](MANUAL_WB_CONVERSION.json)：22包内原件窗口、4彩色表18544个unity因子范围组合；native端口由数值fixture提供。 |
| 原厂UI合同 | [MANUAL_WB_UI.json](MANUAL_WB_UI.json)：3hook、27原件窗口，两独立菜单树共享草稿/后端；原厂数值控件、K绘制。 |

两次输出来自同一macOS arm64源码根，不能证明独立clone或Linux复建。正式备份组使用真实临时目录与注入I/O故障，不代表相机UBIFS。队列与UI原厂对象使用明确替身，没有执行原厂AArch64转换或图像处理。主机“Applied”只验证设置RAM；无native存储ACK、LV/JPEG/IIQ色彩或重启持久验收。

最终绑定见[FINAL_VERIFICATION.json](FINAL_VERIFICATION.json)，安装文件精确SHA见[清单](../../deploy/iq4_7.0.12/SHA256SUMS)。后加入的Manual检查与工具测试是独立补充记录，不被旧历史证据替代。[本版说明](../RELEASE_7.0.12.md) · [操作与验收](../features/manual-white-balance.md)
