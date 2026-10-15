# 7.1.10 验证记录

日期：2026-10-15。源码／原厂字段分析、主机及完整源码构建；本轮未连接或操作相机。

| 层级 | 结果 |
| --- | --- |
| 静态／链接 | 190对象、140 hooks、1439原件窗口通过；没有新增native hook或放宽原件守卫。原厂LV请求、活动、暂停、Running及历史字段按准确身份区分。 |
| 主机 | 51组正式用例、61工具检查通过。覆盖LV请求在native wait中到来、prebody取消间隙、准确Done／RAW、匹配收据竞态、反复LV进出、Off／UIAbort／错误／电源／热保护、卡维护及LV触屏／XT输入。 |
| 构建 | 两个新输出目录各重编译190对象，逐对象／User／FWP一致。macOS arm64、同一源码根；不代表独立克隆或Linux／设备验收。 |
| 安装物 | IQ4_7.1.10.fwp，14,772,531字节，SHA `ecaea27e47521442655aa697938da099a6366baab4405e3be7554c20b79e147b`。 |
| 设备 | 本版未测试。LV退出后的实际准备时间、第一次单次机械触发、持续工作、Black Ref和关机待确认；没有实现同时LV＋机械同步曝光。 |

[源码及原件依据](../../analysis/firmware/standby_lv_resume_103/README.md)记录精确源hash、软件合同和现场反馈。只有实际capture owner在进入body前或接受匹配DoneFlushing收据前取消，才能授权准确请求的无RAW退休例外；接口线程的并发phase样本不能授权。例外仍需要真实Done及native idle；已接受匹配收据的实际照片保留RAW／Done条件和Black Ref。

恢复只在录入的原厂interface线程、native事件队列返回NULL、八项LV状态明确关闭、旧body／事务结束并满足原环境／Ready后发生。用户选择与有效待命区分，暂停中仍勾选Always On、状态显示“实时取景中暂停”，输入守卫允许原厂LV快门／录像。未知／非LV错误不恢复，不改写Ready、LV历史或abort状态。

CURRENT_HOST_TESTS绑定登记的测试和生产源，不等于完整主机预处理闭包或真实OS／传感器事件。SOURCE_LOCK、INPUTS、COMPILE、BUILD_CONTEXT和SOURCE_BUILD绑定本次输入、对象及双构建身份。保留7.1.9显示、7.1.8竖拍透视及7.1.7卡维护；本次主机结果不能代替其设备验收。

[安装与试测](../RELEASE_7.1.10.md) · [待命模块](../../tools/firmware/low_latency_preparation_96/README.md) · [当前能力](../../evidence/CAPABILITIES.json)
