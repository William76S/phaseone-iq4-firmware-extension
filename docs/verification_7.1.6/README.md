# 7.1.6 验证记录

189对象在同一源码根的两个新输出目录完整重编译，逐对象、User和FWP相同；50组正式主机与61项工具检查通过，134 hooks、1340原件窗口通过。

7.1.5点击播放重启的实际报告在 `analysis/firmware/melody_99/DEVICE_REPORT_715.json`。新增六组原厂AArch64指令回归：缺少CThread TLS时重现非法写；合法上下文的互斥控制；普通pthread发布事件；原Buzzer循环回调；消费前清标志后重复投递；退订仍保留pending。外部POSIX和硬件端口被截获。

`CURRENT_HOST_TESTS.json`绑定当前源与全部正式主机用例。后台回归检查正确消费者线程、错误线程拒绝、立即换曲/停止重播等待旧收据、timeout不覆盖、晚callback、警告优先和对象退休。`MELODY_REBOOT_REGRESSION.json`记录相关源和独立原指令检查身份；`MELODY_SHARED_PINS.json`检查10块实际链接UI窗口及652个外来字节变异。

本次没有设备连接、发声或新固件安装。未把缺陷的离线重现和源码修复称为实机成功；实际发声、停止、原厂警告、普通拍摄/Black Ref与关机仍待确认。两次构建同源码根，不是独立克隆或Linux验收。
