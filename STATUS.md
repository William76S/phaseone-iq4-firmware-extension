# 当前状态

**2026-10-13 · 7.0.28 测试版**，P1Linux/IQ **7.00.28**，System **9.00.28**。

新增普通新拍 JPEG 联机路径：保存格式为 IIQ Only 时保持原厂 IIQ；JPEG Only 发送所选 4K／24MP JPG；IIQ+JPEG 分别发送 IIQ 和 JPG。卡与联机共用拍摄入队时的设置快照；无卡渲染直接持有本张 RAW 缓存，不伪造卡来源。卡保存、黑参考和 RAW 像素处理沿用既有实现。设置快照不可用时暂停该照片的联机发送，JPEG 失败不退回发送 IIQ。

**最新实测：** 7.0.28 在 Capture One 16.7.7.19 的一次 **4K、IIQ+JPEG、空命名模板**实测已自动保存、入库并显示 IIQ 和 JPG，JPEG为3840×2880。此前使用 `Name and Camera Counter` 时，主机将有效JPEG强制命名为`.iiq`导致入库失败；这个非空模板问题仍存在。 [主机命名原因](analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md)

已通过一次实拍的临时主机兼容设置：在 Capture One 当前会话的 Next Capture Naming 中清空 Format，Sample 显示 `EmptyName`。新照片实际生成 `EmptyName.IIQ` 和 `EmptyName.JPG`，两张缩略图自动入库，JPG可显示；用户反馈未报错。代价是基础命名变为 `EmptyName`。恢复原命名可选 `Name and Camera Counter`，但该设置下JPEG后缀覆盖问题仍未修复。未更换或重建固件；连续拍摄、JPEG Only、24MP、无卡及断线恢复尚未验收。

存储设置→JPEG尺寸新增只读“联机传输”。“电脑已接收”仅代表原厂 IQP 队列确认，**尚不能确认 Capture One 已解码、保存或显示**。普通新拍 JPG 增加拍摄日期、实际尺寸及方向；旧文件不改写。

| 层级 | 结果 |
| --- | --- |
| 静态 | 完整固件1175个原件窗口及116 hooks通过；新增原厂IQP路由与失败重试挂接，RAW缓存和独立编码器有精确版本检查。 |
| 主机 | 41组正式用例、61项工具检查通过，覆盖格式冻结、卡／联机渲染争用、无卡源、部分传输、ACK、失败保留和Exif；主机替身不执行相机像素算法。 |
| 构建 | 两次完整源码构建各180对象、116 hooks；逐对象/User/FWP相同。 |
| 安装物 | [IQ4_7.0.28.fwp](deploy/iq4_7.0.28/IQ4_7.0.28.fwp)，14628899字节；SHA `4a93e8c65b35918457c606b144b3b859a2a5665d790905ceaabba6b7c5f38bb9`。 |
| 桌面观察 | Capture One读卡器导入窗口选JPEG筛选后，19张真实JPG均可识别；旧样本缺少拍摄日期。这个结果不能验证相机USB枚举或新联机路径。 |
| 设备 | 一次4K IIQ+JPEG在空命名模板下自动正确命名、入库和显示通过；非空原模板仍错误改后缀。JPEG Only、24MP联机、无卡、连续拍摄、断线重连、失败退出、Black Ref及关机仍待实测。 |

联机暂不包括独立DE合成图，也不新增通过相机USB枚举历史单独JPG。未确认传出的无卡照片可能仅存在RAM，重启不能作为保照片的恢复方法。短写或异常写入保留一个有界传输上下文并停止继续发送，不伪造成功。

**7.0.27待命模式仍为未实机测试功能。** 主菜单→相机→待命模式提供Original／原版与Always On／总是待命，每次开机回到原版。仅非XF、ES/LV/帧平均/Dual EXP关闭的普通外接机械快门同步准入；真实RAW入队、原厂Done和恢复空闲后再次准备。读出、所需Black Ref和重准备仍有忙窗口，不保证此时触发接收，未证明等同IQ3零延迟。首张、连续触发、取消、热量和耗电仍待测试。[原版本证据](docs/verification_7.0.27/README.md)

保留7.0.26的4K/24MP两张叠加合成及7.0.25的Dual EXP长帧修正。

已完成 [XFSystem 8.03.3 离线组件比较](analysis/firmware/baseline_803_95/README.md)：IQ4 的 19 个组件中仅 User 变化，其他 18 个及整个 XF FWR 与 8.02.0 字节相同；XShutter Code 从 1.01.6 更新为 1.02.1。新 User 为 6.04.4，动态依赖一致，但旧 1045 个地址窗口仅 42 个相同。当前扩展是完整 User 替换，覆盖安装会丢失新版 User 改动，混合 XShutter／配置组合未验收。该调查没有移植或访问相机，生产基线仍为 8.02.0。

[版本说明](docs/RELEASE_7.0.28.md) · [验证](docs/verification_7.0.28/README.md) · [安装与恢复](deploy/iq4_7.0.28/README.md)
