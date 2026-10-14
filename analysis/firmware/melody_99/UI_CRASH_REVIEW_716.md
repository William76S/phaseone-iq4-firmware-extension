# 7.1.5 旋律点击重启：UI 与通知路径核对

本记录是精确原厂 P1Linux 6.03.21 User 的离线指令审查，输入 SHA-256 为 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。用户反馈 7.1.5 点击播放后立即重启；此次没有设备异常栈、设备连接或音频实测。本文不把静态核对当作全部线程／设备安全证明。

## UI ABI

- `SubMenu` 构造函数 `0x4e5744` 在 `0x4e57e4–0x4e57f8` 以 `this + 0x60` 调用原厂 `OsEvent` 构造 `0x70f12c`。事件使用到 `+0xb0`；原菜单分配 `0x118` 字节，正好包含这只事件。因此 `notify(menu + 0x60)` 的偏移与大小吻合原件，没有找到它是未构造对象的证据。
- 原厂菜单激活 `0x4e7ce4` 在 `0x4e7e08–0x4e7e18` 通过条目 vtable `+0x50` 调用只带 `this` 的激活函数；`0x4e7e1c` 截取返回值低 8 位。扩展替换的槽位、参数和返回零保留页面的合同吻合。
- 原厂 observer 构造 `0x70fe3c` 写入 vtable／queue／name，偏移为 `0/8/0x10`。原厂 vtable 起始 `0xc23a98` 的前两项是析构，第三项是通知函数；扩展对应槽位及常驻对象布局吻合。
- 菜单原生 event 与扩展状态 event 都使用原厂订阅队列，构造／订阅发生在已验证 UI 线程，事件和 observer 进程常驻。扩展的 widget 刷新回调另外检查原 UI TID、queue 和 manager。没有找到后台直接调用 widget 刷新的路径。

## 通知发布与 CThread TLS 的区别

原厂 `OsEvent::Notify` 为 `0x70f2f8`。普通、日志级别为零的路径：

1. `0x70f40c` 对 event `+0x28` 取得原厂 primitive mutex：`0x6becb8 → 0x6bedf0 → 0x6be92c → 0x6be844 → 0x40aae0`。这是 `pthread_mutex_lock`；前置 `0x6ba0b0` 查询的是全局初始化指针，未查询发布线程的 CThread TLS。
2. 注册条目的 vtable `0xc23c90` 在 `+0x10` 指向 `0x710820`。它读取注册时保存的 consumer queue `entry + 0x30`，将 `entry + 0x48` 送入 `0x713c6c`。
3. `0x713c6c` 用 consumer queue `+0xf8` 的 primitive mutex 维护队列，最后调用 `pthread_cond_signal` `0x40ad80`。它没有同步调用 UI observer；UI 收到队列事件后才刷新。
4. 诊断跟踪 `0x70fafc` 可以调用 `0x710b0c → 0x713f60` 取得发布线程 TLS；可见路径只把返回值存入跟踪记录，未解引用该 CThread 指针。原事件构造 `0x70f180` 默认日志级别为零。

因此，**此次没有发现普通 event 通知发布与 Igloo 的 framework mutex 一样，必须解引用发布线程 CThread TLS 的证据**。这不等于已验证所有日志设置、销毁并发、队列损坏或完整 Linux pthread 行为。新的发声桥接仍应统一放在合法原厂线程上下文中；不能因为 UI 通知表面上可发布，就允许 generic pthread 调用依赖 framework TLS 的发声／Igloo 接口。

## 当前判断

UI 的 `menu + 0x60`、条目回调和 observer 基本 ABI 与原件一致，菜单刷新通知采用排队方式，未找到它们立即重启的直接证据。已选修复由音频桥接模块复用原厂 Buzzer 的事件线程，UI 生产实现本轮保持不变。修复后的设备稳定性仍须绑定新安装物验证。
