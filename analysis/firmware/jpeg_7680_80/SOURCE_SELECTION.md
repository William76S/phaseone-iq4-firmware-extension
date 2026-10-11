# 8K JPEG：文件来源、缓存来源与普通拍摄的填包顺序

本页是对 7.0.5「8K 文件来源未接通」的独立静态复核。该反馈对应扩展的
SOURCE 9 / DETAIL 7：入队请求中的 RAW wrapper 已与本任务所持 wrapper
相同，但文件 loader 同时非零，被扩展拒绝。它不表示 RAW 位深不支持，也
不表示相机已经尝试了 8K 像素渲染。

所有地址绑定原厂 ELF `analysis/firmware/extracted/P1Linux_6.03.21.bin`：

```text
SHA-256 9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb
```

地址为 ELF 虚拟地址，以下结论只来自该精确原件。有限登记窗口的入口为
[native_reviewer/README.md](native_reviewer/README.md)；本页所列窗口并非
全部已登记，未登记地址需从精确原件重新反汇编，而不是依赖临时完整 dump。
例如核对普通采集的填包：

```sh
llvm-objdump -d --start-address=0x79ce3c --stop-address=0x79cf18 \
  analysis/firmware/extracted/P1Linux_6.03.21.bin
llvm-objdump -d --start-address=0x8c57f0 --stop-address=0x8c58ac \
  analysis/firmware/extracted/P1Linux_6.03.21.bin
```

运行前须核对上述 SHA-256。该命令只读原件，不连接相机。

## 两条来源可以同时存在；原 consumer 优先选择文件

| 入队 Request 字段 | 实际含义 | 与其他编号的区别 |
| --- | --- | --- |
| `+0x28` | `node+0xdc` 的请求照片编号 | 不等于 catalog index；允许为零 |
| `+0x38` | 文件 loader | 非零时原 consumer 选择文件初始化 |
| `+0x40` | 缓存 RAW wrapper | 指针非零不代表其数据包已填入本照片 |
| `+0x58` | 照片 node | wrapper 的获取和释放以此节点配对 |

`0x48c65c..0x48c670` 允许至少一条来源存在。它们不是互斥联合体。
`0x7b74ec..0x7b74fc` 检查 Request `+0x38`，非零时令 consumer 的文件标志
为真；`0x7b77f4` 据此跳到共同 Settings 初始化，跳过缓存初始化分支。
所以即便 `+0x40` 已持有有效缓存，原厂仍可能同时提供文件 loader。

缓存分支 `0x7b7800..0x7b78f8` 需要完整的一对来源：

1. `0x8c25c0(node)` 取得／保留 RAW wrapper；`0x495094(wrapper)` 返回
   wrapper `+0x40` 的 RAW **数据包**。
2. `0x8c2750(node)` 取得／保留 mono wrapper；`0x4950ac(wrapper)` 返回
   wrapper `+0x40` 的 mono **元数据包**。
3. `0x7b7854..0x7b7868` 要求两包均非零，随后
   `0x7b78f8` 调用 `0x7baadc(thread, metadataMap, RAWpackage, monoPackage)`。

RAW 数据包提供 `+0x0` 的压缩／原始 blob、`+0x2d888` 的 blob 字节数、
大型行列元数据和 style。mono 元数据包提供 `+0x58..+0x6c` 的完整尺寸、
有效尺寸和裁切起点，以及其他拍摄、传感器和校准元数据。
这些包都不是 `0x9227b0` 构造的临时解码像素视图，不能套用其 height/stride
偏移。

另有一个独立字段：RAWpackage `+0x2d88c`（文件分支对应 loader
`+0x3814c`）经 `0x7b7904` 保存，作为 `0x960478` 的第二参数。它是原厂
reader 初始化所使用的标识／选择值；本页不把它等同于 Request 的照片编号，
也不根据数值相近就推断它的完整枚举语义。

## 普通采集在 JPEG 工作之前就建立并填入这对缓存

`0x8c57f0` 建立新采集节点。它在 `0x8c5844` 初始化节点，随后依次调用
RAW、mono 和另一输出资源的 getter：

| 原指令地址 | 原件指令 | 作用 |
| --- | --- | --- |
| `0x8c584c` | `BL 0x8c25c0` | 取得 RAW wrapper，写回 node `+0x88` |
| `0x8c5898` | `BL 0x8c2750` | 取得 mono wrapper，写回 node `+0x90` |
| `0x8c58a0` | `BL 0x8c28c8` | 取得另一输出资源 |

普通采集处理 `0x79ce3c..0x79cf18` 随后实际填入包，而非仅留下空 wrapper：

| 原指令地址 | 操作 | 真实目标 |
| --- | --- | --- |
| `0x79ce44` | `BL 0x4950e8` | 保留 node 及 RAW wrapper 的本地作用域 |
| `0x79ce50` | `LDR x27,[x0,#0x40]` | `x27 = RAWpackage` |
| `0x79ce64..0x79ce68` | mono getter，再读取 wrapper `+0x40` | `x0 = monoPackage` |
| `0x79ce70..0x79ce78` | `x2=0x24e8`，`BL 0x710bb0` | 将拍摄元数据复制到 monoPackage |
| `0x79ce9c` | `STR x0,[x27]` | RAWpackage `+0x0` 的 RAW blob 指针 |
| `0x79ceb4` | `STR x0,[x27,#0x8]` | RAWpackage 的另一辅助指针 |
| `0x79cec4` | `STR w2,[x0,#0x1888]`，`x0=x27+0x2c000` | RAW blob 字节数 `+0x2d888` |
| `0x79cec8` | `STR w1,[x0,#0x188c]` | reader 初始化字段 `+0x2d88c` |
| `0x79cef0` | `BL 0x8c27e0` | 释放本处理作用域的 mono 引用 |
| `0x79cf0c` | `BL 0x8c2668` | 释放本处理作用域的 RAW 引用 |

因此，要求新任务开始时已有 node `+0x88/+0x90` 并非要求 JPEG getter
首次生成 mono；正常采集的原厂链已经建立并写入两包。普通 release 不直接
清空 node slot；显式回收的 `0x8c2738..0x8c2740` 和
`0x8c28b0..0x8c28b8` 才另行归还并清零相应 slot。

不过，这只能证明代码顺序，不能证明用户某次 JPEG 请求到达时缓存未被
逐出、资源仍为本照片所持，或各拍摄模式都走过该分支。getter 在 slot 为空时
会借出一个池对象并写回节点，属于有副作用的资源获取，不是被动读取。
所以新路径应在 retain 前检查已有 slot，再检查 getter 返回的 exact wrapper、
两包、RAW blob 和字节数；不能把新借出的空 wrapper 当作已准备好的来源。

## 最小缓存桥的正确范围

对于已证明准备好的双包缓存，可以只在**本次入队的 private Request 副本**
将 `+0x38` 置零，保留 exact retained RAW wrapper、节点、输出描述符和独立
取消指针。这样原 consumer 会进入它已有的缓存初始化，不需要复制或模拟
文件 loader。

这项桥接必须保持：

- 原 producer 的 Request 和文件 loader 均不修改，原 `0x7d9ae0` 关闭路线
  仍执行；不能把原 producer 的 cleanup 标志一起清零。
- node、RAW wrapper 和 mono wrapper 在入队前取得的引用持续到匹配 consumer
  完整返回及延迟结果发布完成，不能在等待超时后先释放。
- 真正仅有文件来源、缓存缺包或缓存已回收的照片仍拒绝 8K 新路径，并保留
  原 RAW；不能把这项修复称作历史照片的通用文件渲染支持。
- 普通 4K 请求不匹配本次新任务时，保留原厂来源选择和 cleanup。

这些是 7.0.6 候选的缓存来源修复边界，不构成该候选已通过 8K 实机验收。

## 为什么文件来源不能读完 RAW 后立即归还 loader

原文件分支先把两种内容复制到 ICE 内联区：

- `0x7b7574 → 0x7d9278 → 0x7ca6a8`：读取 tag `0x548` 的 **style** 数据；
  这不是 RAW blob。
- `0x7b769c → 0x7d9630`：将 RAW blob 读入 ICE `+0x3fc005c8`，返回实际
  字节数；后续 reader 以该缓冲作为输入。

但 `0x7b7718 → 0x7ba364` 建立 metadataMap 时仍借用数组：
`0x7bb940` 只保存数组长度和指针，不复制数组内容。`0x7bbaa8` 返回 parser
`+0x24e0` 的指针；原 loader 构造器 `0x7d92b8` 让它指向本实例
`+0x15060` 的 scratch。`0x944e88 → 0x948118` 复制 metadataMap 的树节点时，
直接复制其 value 字段（`0x94814c..0x948158`、`0x9481a0..0x9481ac`），
也不是数组 payload 的深拷贝。

本页尚未证明所有 sensor reader 构造／处理方法都会把这些数组再深拷贝。
因此 `0x960478` 返回不能单独作为「可以关闭并复用 loader」的证明。相同
照片编号的原文件分支还可能跳过加载，但继续读取 loader `+0x3814c`。
清零 private `+0x38` 也不会自动沿用先前文件 metadataMap，它会选择另一个
缓存初始化分支。

独立文件来源的候选接口是新建原厂 loader，而非浅拷贝旧对象：原 startup
`0x424948..0x424974` 分配 `0x62c80` 字节并调用 `0x7d92b8`。构造器建立
本实例 parser、vector、scratch 与文件 lease；`loader+0x18` 是 file factory，
`0x7d9988` 通过其虚调用打开文件，`0x7d9ae0` 清理 parser 并归还文件 lease。
当前还缺少独立 card token、共享构造依赖、错误／超时和晚 consumer 的完整
所有权证明，不能据此交付 file-only 实现，也不能 memcpy 含 self-relative
指针与 C++ 对象的 loader。

本页没有修改 RAW、Black Ref、校准、卡路由或生产代码。8K 来源失败时保留
RAW 的条件必须与现有 JPEG 发布完成条件一致。
