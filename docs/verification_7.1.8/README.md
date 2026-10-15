# 7.1.8 验证记录

日期：2026-10-15。仅静态、隔离原厂指令模拟、主机及源码构建；未连接相机或写设备。

| 层级 | 结果 |
| --- | --- |
| 静态／链接 | 140处hooks、1439原件窗口通过；16个拍摄／方向窗口符合原件、每窗≤64字节且无hook冲突。 |
| 原厂指令 | 23个准确指令检查；12组重力→俯仰／方向→照片元数据模拟，12组四个象限边界与实际helper对照；4K实际旋转链另有静态证据，库与传感器边界由替身接管。 |
| 主机 | 51组正式用例全部通过，JPEG worker86场景／收据103组，涵盖横竖4K/24MP、Only/Both、冻结方向、真实倾斜平面、24MP缓冲、取消／边界、LV／遮罩和后RGB失败；61工具检查通过。 |
| 构建 | 两个新目录各重编译190对象，逐对象／User／FWP一致。macOS arm64、同一源码根；不是独立克隆或Linux／设备验收。 |
| 安装物 | IQ4_7.1.8.fwp，14,771,564字节，SHA `734ea2bc0bb3563b4efae572b21abf3ea546d2b079399e2cc8701fa2476fa3b6`。 |
| 设备 | 未测试。竖拍JPEG图像／方向／持续保存、关机恢复、联机与全部既有功能的实机回归待确认。用户挂起的完整硬件现场原因未证实。 |

原件证据为NATIVE_AXES.json、NATIVE_FAILURE_EVIDENCE.json与CAPTURE_PIN_AUDIT.json；检查器在[portrait分析目录](../../analysis/firmware/perspective_portrait_101/NATIVE_AXES.md)。输入源码、对象及双构建身份由SOURCE_LOCK／INPUTS／COMPILE／BUILD_CONTEXT／SOURCE_BUILD绑定。CURRENT_HOST_TESTS绑定显式测试源及登记的生产源／头文件，不等于完整主机预处理闭包或物理像素算法执行。

已明确验证原厂光轴俯仰在横竖旋转时不变；0/90/180/270 RGB在编码前已按原厂方向旋转，不能重复旋转或简单交换pitch与roll。LV只逆映射辅助框；原厂内部未知显示旋转仍保持既有守卫。终止失败仅在准确pending和资源退休已确认时产生，不强清未知持有者，不删除失败RAW。

[安装及试测](../RELEASE_7.1.8.md) · [模块](../../tools/firmware/perspective_90/README.md) · [当前能力](../../evidence/CAPABILITIES.json)
