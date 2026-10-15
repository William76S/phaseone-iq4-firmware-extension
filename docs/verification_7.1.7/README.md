# 7.1.7 验证记录

日期：2026-10-15。本轮仅执行静态、隔离 CPU 模拟、主机用例和源码构建，未连接相机、发送格式化请求、擦除卡或部署固件。

| 层级 | 结果 |
| --- | --- |
| 静态／链接 | 140处hooks、1427原厂窗口匹配。新增格式化适配器绑定原厂确认页、两卡执行点及精确vtable／DTO；未改变原厂格式化结果分支。 |
| 原厂指令 | 七条代表性格式化路径在AArch64模拟器执行；文件系统、设备、命令与等待全部由替身接管。包含卸载失败、设备信息缺失、mkfs／remount失败、正常XQD与CFexpress路径。 |
| 主机 | 51组正式用例全部通过；新增取消／确认／双模式／真实owner排空／异常检查与九条JPEG维护竞态场景。61项构建工具检查通过。 |
| 构建 | 两个新输出目录各重编译190对象，逐对象、User和FWP相同。macOS arm64，同一源码根；不是独立克隆、Linux或设备验收。 |
| 安装物 | IQ4_7.1.7.fwp，14,768,804字节，SHA `815d44def1a2baaefbb8c60c464e6f0c287592aa66f645b62f4e16bc4f3a93de`。 |
| 设备 | 未测试。本版准入缺口与用户全部格式化失败的因果未证实；Original／Always On实际格式化、取消、重新拍摄、SD兼容与待命恢复待验收。 |

源码与输入身份由 SOURCE_LOCK／INPUTS／COMPILE／BUILD_CONTEXT 绑定，双构建比较见 SOURCE_BUILD。主机报告 CURRENT_HOST_TESTS 绑定显式测试源及登记的生产源／头文件；它不代表完整主机预处理闭包，也没有执行相机像素算法。

额外原厂格式化证据见 NATIVE_FORMAT.json／NATIVE_UI.json；源检查器在 [analysis/firmware/xqd_format_100](../../analysis/firmware/xqd_format_100/README.md)。All real format I/O is substituted; no media was erased.

[安装及验收步骤](../RELEASE_7.1.7.md) · [模块合同](../../tools/firmware/xqd_format_100/README.md) · [当前能力](../../evidence/CAPABILITIES.json)
