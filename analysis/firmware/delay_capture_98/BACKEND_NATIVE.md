# Delay Capture 原厂后端依据

范围：TechCam/back 的 Delay Capture 参数扩展为 Off 与 1–30 秒。原厂 XT/XShutter 的独立 CaptureDelay 不在本次修改范围。所有结论来自静态分析和主机测试，没有相机连接、逐档曝光计时或重启保存验收。

输入为 `P1Linux_6.03.21.bin`，11,874,544 字节，SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。精确原字节和窗口 SHA 见 [backend_native.json](backend_native.json)；检查器解析 ELF 的 PT_LOAD 映射，不假定所有数据段等于 VA−固定基址。

## 原始设置与调用合同

| 原厂位置 | 已确认行为 |
| --- | --- |
| `0x57f3a4..0x57f3c4` | 在 Settings+`0x2800` 构造名为 `TechCamDelayedCaptureDelayMs` 的 UInt DTO；初始值 0，通知行为参数 1。名称字符串位于 `0xbb1618`。 |
| `0x414a60` | UInt DTO 构造器。主 vtable `0x9f1c50`、event vtable `0x9f1cf8`、第二接口 vtable `0x9f1d38`；当前值为对象+`0xc0` 的 uint32，通知方式在+`0xc8`。事件对象从 raw+8 开始，名称指针在 raw+`0x10`。 |
| `0x414b28` | `uint32_t getter(raw)`；在原厂 guard 内读取 uint32。单位为毫秒。 |
| `0x4175a8` | `void setter(raw, uint32_t milliseconds)`。原厂 guard 保护赋值；相同值且通知方式=1 时不重复通知，否则写完整 uint32、退出 guard 后调用 `0x70f2f8(raw+8)`。没有 8000 上限、枚举白名单或额外范围 validator。 |
| `0x565c04` | 原 enum adapter setter 从 adapter+8 取得 raw，通过 raw vtable+`0x48` 调用上述 `0x4175a8`，参数不转换成索引。扩展直接复用这个原厂操作。 |
| `0x59631c..0x59634c` | UISettings+`0x23e0` 创建六项 enum adapter，raw=Settings+`0x2800`，label=`0x382`，表=`0xf526f0`，count=6。原值是 0/1000/2000/3000/4000/8000。该表约束原来的 UI 选项，没有约束 raw UInt setter。 |

扩展 API 只接受 0–30 秒，Apply 乘以 1000 后调用原 notifying setter，并用原 getter 两次一致读回确认。读取未知值（超过 30000 或非整秒）失败，不静默舍入。取消、退出和草稿加减不调用 setter。无需修改 raw DTO、枚举表或原厂计时机器码，也不直接写 raw+`0xc0`。

`iq4_delay_bind_98(raw)` 在两个原菜单树中绑定各自真实 raw 对象，校验名称、三个 vtable、通知模式及原件 pins；不通过全局 Settings 地址猜测对象。菜单打开时再次绑定。get/apply 要求 `0x710b0c()` 返回的原厂 `UiIQ4Configurator`（vtable `0xb91f48`）且线程身份一致。非阻塞 Guard 拒绝重入；原生异常返回失败，不伪造成功。

Apply 成功只表示原厂 RAM setter 返回且读回相符。原厂事件通知/正常设置保存路线得到保留，没有独立的磁盘 ACK。若原 setter 在写 RAM 后通知抛出异常，API 返回失败；UI 应重新读取实际值。不能把失败提示解释为必然未更改 RAM。

## 原厂计时顺序（算法不修改）

`XfCameraInterface` 的 RemoteCapture 事件分支 `0x8f7d68` 在 CameraType=3 且 RemoteCapture=true 时，于 `0x8f7dd4..0x8f7df0` 读取配置毫秒数至 interface+`0x5e0`。

1. `0x8f7dfc..0x8f7e10`：remaining **大于 1000** 才为 interface+`0x4f0` 启动第一个 1000ms timer。此时尚未减 remaining。
2. timer observer `0x8f844c` 收到事件后，remaining>1000 时在 `0x8f8478` 先减 1000，将结果写入 Settings+`0x28e0` 的 `TechCamTimeToCapture`，然后于 `0x8f84b4` 再排一个 1000ms timer。
3. 后续事件看到 remaining<=1000 时，于 `0x8f8500..0x8f8524` 请求 DbDoCapture=true。随后 remaining=10 是单独的显示恢复哨兵，再排一个 timer；其下一事件恢复 configured value 显示，不是另一次拍摄。
4. 初次 RemoteCapture 事件若 configured<=1000，则 `0x8f7e00` 直接跳到 `0x8f7e18` 请求 DbDoCapture；**该分支没有先启动一次上述 timer**。

因此 30000 可由完整 uint32 倒计时处理，既无 8000 clamp，也无六项索引。对大于 1000 的整秒参数，此事件链包含相应数量的 1000ms timer 期；这是静态控制流结论。原<=1000特殊路径、事件调度和其余曝光准备的实际耗时仍待设备计时。外部机械快门同步与 back 按钮/电子快门的时间链不能混为一谈。此次只扩参数范围和编辑界面，不调整原算法，也不声称逐档真实曝光延迟已经测得。

## 原显示消费者与新增数值

原 Delay Capture 的 event handler 在 `0x564dbc..0x564e18` 把完整配置毫秒数复制到 TimeToCapture，并缓存所有非零值供开关恢复；`0x565100..0x565174` 在 Off 与该缓存之间切换，不夹到 8000。

原倒计时显示不依赖六项枚举：`0x563474..0x56348c` 绑定 Settings+`0x28e0`，`0x564294..0x5642ac` 将其交给控件，`0x5659d0` 存到控件+`0x98`。控件绘制 `0x54a658..0x54a6bc` 读取 UInt，用 `0x10624dd3` 的乘法/移位进行 uint32 整除 1000，再以 `%ds` 写入 10 字节缓冲；30s 可以表示，无 enum 查表。

通用 enum adapter 对六项之外的值返回缺失索引 -1（`0x5a17c0`）。文本函数 `0x5a1100` 和 label 函数 `0x5a11f0` 均先检查 unsigned index<count；缺失 label 返回 -1，没有对 index=-1 进行表外读取。不过旧文本函数的越界分支只记录日志，不承诺写入新文本，所以新增菜单叶必须接管显示与点击；不能只替换写值后端就声称旧菜单可正确显示 30 秒。

若回退原厂或不含此扩展的旧固件，应先在新界面设为 Off 或原列表值 1/2/3/4/8 秒。回装固件不会自动撤销保存的普通设置值。

## 离线复核

从仓库根目录运行：

```sh
python3 tools/firmware/delay_capture_98/check_original.py analysis/firmware/extracted/P1Linux_6.03.21.bin
c++ -std=c++17 -O2 -Wall -Wextra -Werror -DIQ4_DELAY_BACKEND_HOST98 tools/firmware/delay_capture_98/backend.cpp tools/firmware/delay_capture_98/test_backend.cpp -o build/delay98-test-backend
build/delay98-test-backend
```

检查器绑定原件 SHA、29 个原字节窗口和五组 runtime pins，并检查 getter/setter、timer 顺序、毫秒数值格式化、enum 缺失值边界。主机测试覆盖范围/单位、取消只读、错误对象、未知原值、线程、原通知、读回失败、异常和重入。AArch64 Linux 源文件交叉编译通过仅表示目标 ABI 编译成立，不等于已链接交付或设备验收；最终构建身份由主构建记录提供。
