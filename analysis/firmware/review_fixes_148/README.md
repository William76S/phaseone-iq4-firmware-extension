# 7.6.1：修复录像控制推进和JPEG结果复用

2026-10-25。承接[7.6审查](../../../docs/reviews/2026-10-25-7.6.md)，只修改录像session/controller与联机共享判定，不改图像算法、原厂RAW、Black Ref、曝光时序或频率策略。未访问设备。

## 录像：区别控制任务与录制任务

录像模式刚开启时，会话可以仍为C_IDLE/W_IDLE，但控制器还在等待新尺寸帧，或等待拍摄忙碌状态解除。7.6提前进入无限等待，导致原来的200ms控制事件被跳过，快门准入无法更新。

`control.c`现在由原UI线程发布“模式已启用或存在未完成分辨率事务”。`session.c`只读取这个原子`control_active`，不跨线程读取控制器私有字段。新接口`iq4_f4_session_control_active_on_ui_146`只在值改变时递增唤醒代次：启用模式能唤醒已经睡眠的线程，正常周期回调不会反复自我唤醒。关闭模式后，未完成的普通LV分辨率恢复继续推进；事务完成才停用心跳。录制、停止、排空、保存和异常所有者的原有处理保持。

新增`test_control_session146.c`将真实控制器与真实会话链接在一起，通过实际pthread和控制事件推进，不从测试代码手动调用control_tick。覆盖真正睡眠后的重新开启、延迟新尺寸帧、临时忙→可用、空录制开始/停止、关闭后的异步恢复、退出LV和shutdown。原7.6运行同一用例在控制事件断言失败；修复后通过，ASan/UBSan通过。原21个session场景、controller和DVFS用例也通过。详见`IDLE_CHECKS.json`。

## JPEG：路由位不是成片身份

原`policy_snapshot113`在拍摄入队时将jpeg_mask/raw_mask设为零，实际存储路径稍后才确定。7.6的共享请求和offer都要求非零jpeg_mask，导致真实拍摄无法进入共享。

`share146.inc`现在以非零共同照片token、node及合法格式/尺寸/裁切策略准入；比较时只在本地副本清零jpeg_mask/raw_mask，保留其余全部策略、时间和姿态的精确匹配。没有回写或伪造路由、发布成功信息。JPEG Only与R+J都能使用共享；IIQ Only、旧代次、不同照片、不同效果/姿态、内存分配失败仍拒绝或沿原独立渲染。

更新的真实router测试使用生产形状的零mask快照，并覆盖card后续填入路由的情况。旧实现运行新测试失败；修后通过。生命周期测试含16种mask变换、晚到旧请求、重复领取、并发副本、退出回收和OOM；两个测试均通过ASan/UBSan。详见`SHARE_CHECKS.json`。

共享发送的是卡端实际已编码成片，不宣称它与不同资源条件下再独立渲染的结果逐字节相同。可选光晕/颗粒发生已支持的内存不足跳过时，共享也沿用该有效卡成片。卡保存与IQP确认仍独立；没有常驻JPEG缓存或等待卡完成的新机制。

## 构建与复现

相对7.6仅对象52(session)、53(controller)、180(tether router)改变，其余207只对象保持。完整构建和最终主机回归身份见[发布验证](../../../docs/verification_7.6.1/README.md)。目标硬件帧率、发热和真实卡/IQP组合待实机测试。

```sh
python3 tests/run_current.py
python3 tools/repro/build.py --jobs 4
```

重点用例：`video_control_session146`、`video_idle_session146`、`video_dvfs_activity`、`jpeg_share_lifecycle146`、`tether_jpeg_router`。本目录保留修复前预期失败及修复后通过的结果；不修改旧发布验证记录。
