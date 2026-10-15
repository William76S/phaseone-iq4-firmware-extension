# 7.1.11 验证记录

日期：2026-10-15。全部为离线检查，本轮未连接相机。

| 层级 | 结果 |
| --- | --- |
| 原厂分析 | 28条精确AArch64指令、6种复用节点迟填方向、4组原厂RGB编码参数；目录锁内填写方向、释放锁后才发布存储工作。 |
| 主机 | 51组正式用例、61工具检查通过。收据129组包含节点旧方向、目录回调后冻结、连续重试、身份变更、目录拒绝／异常及锁争用；普通JPEG范围回退核原RGB、失败保RAW；完整24MP渲染后native7终止，真实busy及迟到消费者不强清。 |
| 构建 | 两个新输出目录各重编译190对象，逐对象／User／FWP一致；140 hooks、1444原件窗口、loader／异常展开／打包检查通过。同一macOS arm64源码根，不代表独立克隆或Linux验证。 |
| 安装物 | IQ4_7.1.11.fwp，14,773,347字节，SHA `cdecea9061094af790df9ebf2548a227ca834dbea2ca5d2848bcc10c19137fac`。 |
| 设备 | 本版未测试。竖拍4K／24MP、两输出格式、校正方向、连续保存及正常关机待实机确认。 |

[原厂时序依据](../../analysis/firmware/portrait_jpeg_save_104/NATIVE_READINESS.md)说明确定的软件缺陷及证据边界；不声称已确定现场红灯问题的全部原因。[生命周期核对](../../analysis/firmware/portrait_jpeg_save_104/LIFECYCLE_REVIEW.md)区分原厂同一个返回7的不同来源。

超出有效校正范围只退回原RGB，不退回缩略图或不可信来源。状态在实际卡发布或IQP ACK后更新；ACK不等于Capture One已完成文件入库。RAW／Black Ref、校准和未知占用条件未扩大。

SOURCE_BUILD、SOURCE_LOCK、COMPILE及CURRENT_HOST_TESTS绑定本次实际输入和产物；主机模拟不等于完整设备／操作系统时序。[安装与试测](../RELEASE_7.1.11.md)
