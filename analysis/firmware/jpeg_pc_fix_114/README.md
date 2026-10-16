# JPEG裁切与透视校正交接修复

7.1.20修复[7.1.19审查](../jpeg_crop_follow_113/PC_COMPAT_REVIEW_20261017.json)的四项P2；[结果](RESULTS.json)绑定源码、固件、测试范围和限制。

- [收据快照](RECEIPT_SNAPSHOT_CHECKS.json)：217组，锁忙重试、不重复读取参数、无半取得的票据、RAW／Black Ref排除。
- [照片状态](PHOTO_STATUS_CHECKS.json)：真实状态模块，旧／新／同照片顺序、失败优先、并发、ASan／UBSan及TSan。
- [联机路由](TETHER_ROUTER_CHECKS.json)：当前角度、失败回报及共享照片编号，正常和TSan。
- [修改范围](SCOPE_CHECKS.json)：原件输入、原厂hooks和现有几何／重采样帮助代码保持。
- [原厂运行期窗口](DELAY_RUNTIME_PINS.json)与[收据窗口](RECEIPT_RUNTIME_PINS.json)：最终User接受。

[完整构建与正式主机检查](../../../docs/verification_7.1.20/README.md)。本轮未访问相机；所有测试是主机或静态结果，不证明实际RAW动态范围、设备内存余量、卡保存或Capture One入库。
