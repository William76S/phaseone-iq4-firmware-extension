# IQ4 7.0.32：重准备修复与同步诊断测试版

2026-10-13 · P1Linux/IQ **7.00.32** · System **9.00.32**。

修复一个会阻止下一次自动准备的路径：普通 RAW 已被原厂队列接受，但卡保存收据的 try-lock 争用可能漏掉待命模块的入队通知。本版在入队前独立保存普通照片身份，在原厂入队明确成功后通知待命模块，不再依赖卡收据锁。原厂 Done、空闲和准入检查仍须通过；RAW 处理与所需 Black Ref 保留。

新增只读测试页 **Main → Camera → Standby Mode → Sync Diagnostics**，显示拍摄阶段、首个准入阻挡原因、请求／arm／RAW／Done 计数及原生同步通知。页面不会发起拍摄。`Request to Arm` 是软件请求到 arm 调用；`Arm to Sync` 是 arm 调用到匹配 DoneFlushing observer 返回，**不是电气边沿延迟或硬件 Ready 测量**。其他事件时间同样来自软件观测。`Observation Losses` 显示丢失记录／时钟错误；`Not Measured`、`Busy` 或 `Unavailable` 不代表成功。观测争用不等待，缺失生命周期记录会使本次时间结果失效。

## 给朋友的测试步骤

1. 核对安装包校验和，安装后确认 P1Linux 为 **7.00.32**。连接外部机械快门及匹配同步线，使用非 XF 技术相机模式；关闭 ES、LV、帧平均、Dual EXP 和拍摄工具，将 Delay Capture **Apply 为 Off**，使用普通 RAW 拍摄及有足够空间的卡。保留 Black Ref 设置。
2. 选择 **Always On**，查看诊断页。记录阶段、Admission、Request / Arm；若被阻挡或计数不前进，记录页面与报错，不把模式勾选当作已准备成功。
3. Request / Arm 前进后，等待 **30 秒以上**，只释放一次外部机械快门，不按后背虚拟快门。确认得到完整照片，记录 RAW / Done 与错误信息。
4. 等读出、保存及所需 Black Ref 结束，确认出现下一次 Request / Arm，再释放机械快门，检查第二张照片和计数。忙碌及重准备期间不要连续强行触发。
5. 选择 **Original**，确认手动操作恢复；正常关机、再开机应默认 Original。记录实际固件版本、测试步骤和结果。机械测试期间不要混用 Capture One／IQP 遥控拍摄。

本版**未实现实时 LV 持续刷新同时接收完整 RAW**，仍要求 LV 关闭；读出、Black Ref 和重准备有忙窗口，不承诺全天候无间隙接收。用户目前没有镜头／机械快门，本机只读 Capture One 识别的是 **7.00.31**，不是本版机械同步或设备验收。主机测试不能代替朋友的实拍结果。

## 安装与恢复限制

沿用原厂卡载更新流程，稳定供电，事先保留当前可用包、匹配原厂包、照片与 `XFSystem.set`。校验交付目录的 `SHA256SUMS` 后，将对应 FWP 放到卡根目录，经原厂菜单更新并重启核对版本。本项目仍基于 XFSystem **8.02.0**，只替换 User，没有移植 8.03.3。

禁用请选择 Original，正常重启也会回到 Original。应用正常运行时可通过原厂菜单回装事先保留的可用包；这不证明应用无法启动时的独立恢复通道已验证。

[模块实现与限制](../tools/firmware/low_latency_preparation_96/README.md)
