# Manual WB 转换调用合同

此模块复用原厂 `P1Linux 6.03.21` 的传感器表和 Kelvin/tint 转换，不重建校准表，不改变 RAW 像素。输入原件 SHA-256 为 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。机内运行前必须由后端检查 `conversion_pins.h` 的全部指令，并校验借用的原厂实例；完整离线函数窗口和数值筛查见 [CONTRACT.json](../../../analysis/firmware/manual_white_balance/conversion/CONTRACT.json)。

界面范围是扩展策略：2500–10000 K，步进10／50／100 K；Tint −30 至 +30，步进0.1／0.5／1。扩展明确采用 `native_tint = UiTint * -0.001f`，与原厂 AutoWB 内部消费者的 −1000 / −0.001 双向缩放一致。它不是已证实的原厂菜单刻度，也不承诺与 Capture One 等软件等价。原厂 `0x7e30f4..0x7e3104` 和 `0x7e3208..0x7e321c` 都是 float 运算，没有 tint 整数舍入；扩展逆转换按色调最近0.1、温度最近10 K舍入。自7.0.18起，内部`Iq4ManualWbValues84.tint_tenths`及backend/forward/inverse整型色调参数均以十分之一为单位（1表示0.1，范围−300至300）；传入原厂前乘−0.0001。不是扩大原−30至+30的物理范围，原厂RGB预设和44字节备份布局不变。

`conversion.h` 的 `supported/forward/inverse` 以成功 `1`、无效输入 `0`、不支持 `-1`、原厂调用失败 `-2`、数值拒绝 `-3` 返回。必须比较 `== IQ4_MANUAL_WB_OK84`；不能用非零值表示成功。所有失败保持输出不变。`inverse` 返回界面范围内的近似可表示值，不会静默裁剪范围外的现有 Custom3。

后端拥有实例和线程校验。正常启动把原厂转换器传给 IFM 构造函数 `0x7b52c4` 的 `x4`，并保存为 `IFM+0x1b0`。图像处理 holder 的构造函数 `0x7d92b8` 也保存为 `holder+8`。转换模块整体快照原厂处理器 `+0x13c..+0x15f`，取得 R/B 校准因子与借用的传感器 helper；再整体快照 helper 的单色标记 `+0x14` 和传感器枚举 `+0x34`。机内默认 read port 通过有界 `iq4_native_self_read_01` 做两次内核复制，字节完全一致才接受，避免裸指针解引用。正常生命周期中 R/B 因子的原厂 setter `0x7e7904` 只有启动调用 `0x41e2d8`，在 IFM/LV holder 创建前完成。该枚举显式传给局部 loader，避免依赖共享缓存的最后选择值。

每次转换在栈上建立独立、16 字节对齐的 `0x160` 字节原厂上下文：

1. `0x7e1fe4(local, helper)` 构造；`x0` 为局部上下文，`x1` 为 helper。
2. `0x7e7904(local, red, blue)` 复制已初始化的校准因子；`s0/s1` 为 float。
3. `0x7e2d6c(local, sensor_enum)` 读取原厂静态表；`w1` 为快照的枚举。
4. `0x7e2a30(local, kelvin, native_tint, &x, &y)`：`w1` 整数 K，`s0` float Tint，`x2/x3` 两 float 输出，`w0` 布尔。
5. 逆转换 `0x7e205c(local, x, y, &kelvin, &native_tint)`：`s0/s1` 两 float，`x1/x2` 两个必需输出指针。

构造路径只初始化字段并调用 `memset(local,0,0x48)`；factor setter 只读取 helper 的单色标记并写局部字段；loader 只读取 helper/静态表并填局部内嵌节点。以上有限路径没有 heap 分配、没有持有新资源，也没有锁；不需要析构或释放。不要对共享 IFM processor 调用 loader、factor setter 或写表；它可能同时用于 LV、拍摄或回放。

坐标是 `R/sum` 和 `B/sum`，不是 CIE xy。恢复 `(R,G,B)=(x,1-x-y,y)` 后除以最小分量。严格拒绝非有限数、零/负分量、或归一增益大于 8；不会用 clipping 悄悄改变用户指定颜色。原厂自定义枚举 5/6/7 跳过预设使用的校准因子乘法，所以从已校准节点恢复的 RGB 可以直接交给 Custom3，无需再乘或除 R/B 因子。

loader 最多 20 个 `12` 字节节点，从局部 `+0x4c` 开始；`+0x48` 为 count。准备阶段检查 count、严格递增 Kelvin、有限正 simplex，以及所用温度范围的非退化几何。传感器枚举 0x1d/0x20/0x21 的表全部 R=G=B，所有坐标节点相同，forward 会产生 `0/0` 斜率；单色或未知类型不支持手动色温/色调。

`check_conversion.py` 可在仓库根运行：

```sh
python3 tools/firmware/manual_white_balance_84/check_conversion.py \
  --output analysis/firmware/manual_white_balance/conversion/HOST_CONVERSION.json
```

该检查绑定完整原件、29 条运行时指令以及发布校验器可解析的 22 个有限字节窗口；它保留筛查四张彩色表在单位校准因子下的18,544个粗网格组合（100 K／1），不是新增细网格的穷举验证。当前host fixture另外核对10／50／100 K和正负0.1／0.5／1输入确实传给原厂端口。host fixture 明确替代 native ports，覆盖非法借用状态、局部上下文隔离、失败输出不变、单色/坏表、NaN、无穷、边界零值、增益过限和逆转换展示舍入。它没有执行 AArch64 转换，也没有访问相机。实际传感器校准下逐次结果仍须机内数值门控；Custom3 持久化、LV/JPEG/IIQ as-shot metadata 和设备验收由后端及发布验证另行负责。
