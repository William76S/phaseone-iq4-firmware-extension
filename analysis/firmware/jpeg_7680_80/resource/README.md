# 7680 JPEG：原厂缓冲与渲染工作区

这里记录静态分析，输入为原厂 `P1Linux_6.03.21.bin`，SHA-256：
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。
地址均为 ELF 虚拟地址；脚本从 `PT_LOAD` 映射读取，并在输入哈希不符时停止。
这些结果没有经过本版本设备验证，不能证明 8K JPEG 已可导出。

```sh
build/research-tools-80/bin/python analysis/firmware/jpeg_7680_80/resource/inspect_resources.py \
  --output build/jpeg-7680-analysis/resource/RESOURCES.json
```

隔离解释器需要 Capstone 5.x。脚本只读原件，只有显式 `--output` 才保存报告；
报告包含各地址区间的 SHA-256、短反汇编与精确指令检查。

## 原厂 JPEG 的两个输出缓冲

`ImageFileManager` 在 `0x4872b4..0x4872cc` 分配 `0x07f4ce28`
字节，再调用 `ImageFileInterface` 构造函数。接口对象内部包含两个固定像素区：

| 资源 | 相对 ImageFileInterface 的位置 | 容量 |
| --- | --- | --- |
| JPEG RGB 像素区 | `+0x1010..+0x3fa6e10` | 66,739,712 字节 |
| 第一描述符 | `+0x3fa6e10` | 24 字节 |
| 第二像素区 | `+0x3fa6e28..+0x7f4cc28` | 66,739,712 字节 |
| 第二描述符 | `+0x7f4cc28` | 24 字节 |

`0x495d64..0x495dd4` 将两只描述符初始化为 format=0、3840×3840、
原厂对象内像素指针。`0x45fe8c` 只写字段，format=0 时在
`0x45ff74..0x45ff8c` 设置 stride=`width*3`。它不分配像素，也不验证容量。

所以把描述符宽度改为 7680 或抬高编码器范围检查，会产生真实的容量缺口：
7680×5760 RGB24 需要 **132,710,400 字节**。不能连用两个原厂像素区，
中间存在描述符，第二像素区还承担其他输出。

`0x496ab0` 原厂消费者以固定第一／第二描述符和 `0x03fa5e00` 容量调用
`0x48c394`。独立拥有的 RGB 描述符必须让这个容量参数、最终像素指针、
宽高与 stride 一致，不能只改变其中一个字段。

## 渲染工作区更早就会不足

ICE 构造函数 `0x7b53c8..0x7b53e0` 调用 RenderEngine 构造函数
`0x962058`，传入 ICE 对象 `+0x5c8` 的内联区域，总容量
`0x3b600000`（996,147,200 字节）。`0x9621e4..0x962200` 为 cache
保留 80 MiB，再将以下字段写入 RenderEngine：

- `+0x198`：剩余容量 `0x36600000`，即 **912,261,120 字节**。
- `+0x1a0`：对应的剩余工作区指针。

`0x963d58..0x963d7c` 还会从该工作区消耗解压 RAW。
`0x9222d0` 的真实大小计算是
`decodedView.physicalHeight(+0x14) * decodedView.stride(+0x50)`。
**这个参数是 `0x9227b0` 构造的栈上临时解码视图（`sp+0x360`），
不是 `0x495094` 返回的完整 RAW 数据包。** 旧分析将两种对象统称 `rawRep`，
这个名称容易导致错误的地址读取；不能用数据包的 `+0x14/+0x50` 做高度和
stride 验证。真正临时解码视图的 stride 也通过 `0x922540` 供原厂像素流程使用。

`0x495094` 只返回 RAW 池对象 `+0x40` 的数据包指针。
原厂消费者从该数据包的 `+0x0` 取得 RAW blob，并读取大型元数据区和 style。
与此同时，`0x4950ac` 返回 mono 池对象 `+0x40` 的另一元数据包。
`0x7baadc(thread, map, RAWpackage, monoPackage)` 从 **monoPackage** 的以下
字段接入渲染元数据；不能把这些字段放到 RAWpackage 上读取：

| mono 元数据包字段 | 元数据 key | 原厂 reader getter |
| --- | --- | --- |
| `+0x58`，完整宽度 | `0x108` | `0x943378` |
| `+0x5c`，完整高度 | `0x109` | `0x9431f8` |
| `+0x60`，裁切起点 x | `0x10a` | `0x943078` |
| `+0x64`，裁切起点 y | `0x10b` | `0x9437f8` |
| `+0x68`，有效宽度 | `0x10c` | `0x943978` |
| `+0x6c`，有效高度 | `0x10d` | `0x943c88` |

进入像素 hook 前，`0x7b7a54 → 0x960478` 已从本次元数据初始化
`RenderEngine+0x1a8` 的 reader。上述 getter 的调用约定为
`uint32_t getter(uintptr_t reader)`。`0x963ae0..0x963d28` 将这些值传给
`0x9227b0`；它给 `0x922170` 临时视图构造器固定传入 16 bit，实际物理
尺寸／stride 的静态预算为：

```text
physicalWidth  = max(fullWidth,  cropX + activeWidth)
physicalHeight = max(fullHeight, cropY + activeHeight)
decodedStride  = align32(physicalWidth * 2)
decodedBytes   = decodedStride * physicalHeight
```

这是从真实 reader 和视图构造器得到的预算，不能称为已测得的机内分配量。
扩展必须在 64 bit 中检查加法、乘法和合理的几何范围，并保留原厂内部容量
检查和返回像素视图的边界检查。不能用 IIQ 文件长度或数据包头部替代它。

原厂 `0x48c394` 也支持两条不同的源路径：缓存 RAW 对应 request `+0x40`；
文件 loader 对应 request `+0x38`。`0x48c65c..0x48c670` 只要求至少一条
存在，两者可以同时非零；原 consumer 此时优先选择文件。`node+0x88` 非零
只是 RAW wrapper 的存在判断（`0x48d940`），不证明对应的 RAW/mono 两包均
已准备好。普通采集会先建立两只 wrapper，再填入 RAW blob 和 mono 元数据；
最小新桥仅在 exact retained 双包缓存准备好时清零 private Request 的文件
指针，保留原 producer 的 loader cleanup。真正 file-only 来源仍没有接通，
不能把这类范围拒绝解释成 RAW 本身不受支持。完整原指令和所有权边界见
[SOURCE_SELECTION.md](../SOURCE_SELECTION.md)。

原生 `scale>0.5` 分支确实存在：先把 scale 暂改为 1 调用完整 RAW processor，
再恢复 scale，建立缩放后的 RGBA 和 mono 视图并进行缩放。这是软件路径存在的
证据，不是现有工作区足够的证据。以 14204×10652 输入为例，紧凑 stride 下界为：

| 同时使用的内容 | 下界字节 |
| --- | ---: |
| 解压 RAW，按每像素 2 字节 | 302,602,016 |
| 全幅 RGBA8 与 mono8 | 756,505,040 |
| 7680×5760 的缩放 RGBA8 与 mono8 | 221,184,000 |
| 合计 | **1,280,291,056** |

这比原厂可用工作区多 368,029,936 字节，尚未包括对齐、操作边界、线程 scratch
和 cache。仅扩展 JPEG 的 133 MB 最终 RGB 缓冲，无法解决这个渲染工作区问题。

原厂 `0x919d58` 的 CImageBuffer 在 caller 提供的工作区创建像素视图；
`0x903f70` 不分配像素。`0x919ef8..0x919f08` 和
`0x91aee0..0x91aef0` 对所需工作区检查容量。不能因 metadata 的 `new`
调用存在，就认为每个高分辨率像素面会自动申请足够的内存。

## 分块与回放路径的边界

原厂回放 `LoadZoomPan`（`0x487f50`）可请求 RAW 的局部 ROI，再用
`0x487e98` 按原厂 orientation 转换，交给相同 ICE 渲染服务。
它不是把全部 RAW 以全尺寸 RGB 存在回放屏幕缓冲里。

RenderEngine Settings 的 RAW ROI 字段是 `+0x2b8=y`、`+0x2bc=x`、
`+0x2c0=width`、`+0x2c4=height`，坐标顺序不能反过来。
`0x961ce0` 的原厂全倍率行选择会扩展 40 行并将起点向偶数对齐。
这说明处理需要邻域和 Bayer phase，不能把相邻象限当作互不相关的独立照片。

四分之一 ROI 的紧凑预算可降到约 547 MB（包括全幅 RAW 输入、单块原尺寸
RGBA/mono、单块 3840×2880 输出）。该数字只表明值得继续调查。
必须证明原厂中间缓冲实际按局部 ROI 而非全幅分配，还要处理边界邻域、
全局色调／镜头校正、缩放取样相位和拼接接缝；预算本身不证明图像正确。

不要随意替换共享 RenderEngine 的 `+0x198/+0x1a0` 再 free：原厂有跨次工作
的 pyramid/cache 对象，相关指针是否被保留要单独证明。当前证据没有给出
可以任意扩展此内联工作区的公共 API。

## 借用、完成与失败退出

原厂 try-borrow `0x4979d0` 使用 IFM `+0xfb8` mutex，递增
`+0x7f4cc40` refcount，返回第一描述符。归还 `0x497a9c` 先 refcount--，
再调用 mutex unlock（`0x712204`）。mutex 的 policy=0，允许同线程递归，
成功借用只能证明排斥其他线程，不能证明只有一次借用。替换资源至少需检查
真实 owner TID、refcount=1 和本次 JPEG 工作身份。

ICE 在 `0x7b8218..0x7b8250` 完成 RGB 拷贝、`0x7b8254..0x7b8298`
完成 mono 拷贝，之后在 `0x7b8308` 发布结果。这可以作为追踪真实完成的定位点。
原厂取消字段或 10 秒等待返回不能证明 worker 已停止：取消检查与最终拷贝之间
存在时间窗口。任何新像素缓冲都必须持续有效，直到匹配本请求的 worker 终止／
完成被证明；等待超时后不可以立即还原描述符并释放仍可能被写入的内存。

队列复制函数 `0x48ed70` 只复制输入与输出指针，不替请求取得资源所有权。
原厂 RAW 获取 `0x8c25c0` 调用 pool 的 `0x6f07cc`，在 `0x6f0910..0x6f091c`
递增 RAW 对象 `+0x18` 引用计数；`0x8c2668` 配对递减。照片节点的
`0x8c253c`／`0x8c2568` 则分别通过 `0x8c6d3c`／`0x8c6ecc` 递增／递减
节点 `+0x20`。`0x8c2594` 是回收分支，不能当作普通 retain 使用。

ICE 到 `0x7b7810` 才取得自己的 RAW 引用。若任务还没有出队，producer 超时
退出在 `0x48cc00` 释放 RAW，随后 `0x48cc24` 析构节点作用域，新请求可能迟到
并触摸已归 pool 的输入。因此仅隔离输出缓冲不够；新任务必须在入队之前取得
精确节点及 RAW 引用，并保留到精确完成点。单独保住节点也不能替代 RAW 引用，
因为节点中的 RAW 指针不等于 pool 的有效引用计数。

原厂请求的取消指针指向共享队列 `+0x789`；下一次 JPEG 请求会清零该字节。
新路径若支持超时后其他原厂工作继续，需使用独立、仍存活的取消标志，不能让
下一次请求重新启用旧渲染。迟到结果还要与 index、节点、输入、输出描述符及
本次代次绑定，不能误唤醒新的原厂任务。结果发布之后的原厂请求析构只析构
其中的矩形对象：`0x48ed4c` 调用 `0x457ca4`，后者只重写 vtable 指针，
没有字符串或堆内存所有权。不能据此推断队列自动持有 RAW 或最终像素缓冲。

新的完成 fence 还要覆盖延迟结果发布本身。原厂 `0x48fff8` 先给结果属性赋值，
调用通知，再返回；producer 可能在该调用返回之前已醒来。只有原 consumer
完整返回、延迟发布也返回以后，才可以把本请求标记为完成并释放输入与输出。
正常完成以后，无关的下一次 consumer 返回也不能再次发布旧请求。

## 局部渲染坐标与临时视图

原厂 **Request 使用 `{x, y, width, height}`，Settings 使用
`{y, x, width, height}`**。请求矩形包含 vtable，四个数值在
`+0x10/+0x14/+0x18/+0x1c`；consumer 在 `0x7b7dc0..0x7b7e04`
交换两个坐标后，写到 Settings 从 `+0x10` 开始的普通矩形。
`0x982498` 分别把 height 加到第一坐标、width 加到第二坐标，
`0x963de8..0x963e30` 把 derived y 乘 stride、derived x 乘两个字节，
可相互核对 Settings 的约定。旧文本把 Request 也写成 y,x 是错误的；
不能因偏移相同而把两个对象当作同一种 ABI。
完整交换、零角矩阵、半像素取整与贴边覆盖证明见
[REQUEST_GEOMETRY.md](../REQUEST_GEOMETRY.md)。本目录的资源研究和该文档
是当前分析入口，旧冻结报告保留当时的检查记录，不会因后来修正而被重写。

consumer 在请求 `+0x71=0`、scale=1 时，仅把宽高各增加 5 个像素作为原厂
邻域；`0x7b7d90/0x7b7dac` 对应的两个 leading 分支不进入，所以请求原点
保持不变。该行为与 CImageBuffer 的内部 padding 不同：`0x903f70` 的 w3
参数会在两侧各加相同 padding，并把 region 起点偏移到 padding。读取像素时
应使用 `0x9043c8` region getter；直接使用对象 `+0x28` 的 BASE 指针会把
边界当作实际图像。

Settings 的 derived ROI 位于 `+0x2b8`，但在 `0x963a28` 调用前未必已初始化。
当 Settings `+0x291=0` 时，原厂先执行 `0x964240..0x96428c` 的几何变换前缀。
该前缀可按相同 ABI 在 private 请求上预先运行，用于输出容量和原点校验：

```text
alignas(16) matrix[0x118], transform[0x128]
984670(matrix)
9846c0(matrix, settings+4)
9834e8(transform, matrix, settings)
982498(transform, settings+2b8, settings+10)
983540(transform)
9846b8(matrix)
```

两个构造／析构在此路径不取得堆资源；transform 保存矩阵副本和 Settings
指针。这里不要求更改 `+0x291`：保留原厂分支让实际 render 再做相同变换。
若 derived 原点或区域不匹配应拒绝本次新尺寸输出，不能只按 JPEG 文件尺寸
认定正确。实际像素、边界一致性和机内吞吐仍须设备验收。

最终 consumer 的 RGBA view 格式编号为 5（4 字节），mono 为 12（1 字节）。
`0x7b982c` 对每个 RGBA 像素跳过一个字节、复制余下三个字节；`0x7b976c`
对 mono 做逐字节复制。字节表位于 `0xdc4628`。内部处理中还存在格式 13
的两字节辅助视图，因此上面的 RGBA/mono 预算是最终平面的下限，不能当作
完整峰值。原厂 `0x919f08/0x91aee0` 容量检查与新路径的实际 view 范围检查
都必须保留。

## JPEG 编码器的真实尺寸与输出边界

`0x98d8a8` 是原厂 RGB JPEG 编码入口，依次传入 encoder、RGB 指针、width、
height、quality、输出指针和容量。它调用 `0x98d680`，后者将实际 width/height
写入 compressor `+0x30/+0x34`；RGB 三通道默认 stride=`width*3`。这些字段
没有被强制改回 3840。原厂 compressor start 经 `0x9a39e0 → 0x9a7e18 →
0x9a8d50`，普通路径在 `0x9a9090` 复制输入尺寸，在 `0x9a8de0..0x9a8df4`
检查两维是否大于 **65500**，并检查 width×components 是否能存入 uint32。
7680×5760、stride=23040 在这些静态尺寸检查内。附近的 32767 常量属于色彩
转换／量化查表，不能据此宣称 JPEG 图像维度被限制为 32767 或 4K。

但输出容量有另一项重要约束。`0x98d700` 调用 `0x9a28d0`，把当前输出指针
与容量的**局部栈变量地址**交给 growable memory destination。caller 提供
非零指针和容量时，`dest+0x38` 的 malloc-owned 指针初始为零；初始缓冲填满
以后，`0x9a26e8` 会申请两倍容量、复制旧内容，只释放非零 `dest+0x38` 指向
的此前增长缓冲。因此它不会 free 原厂 task 的内联输出区，但会改成新的 malloc
缓冲。终结函数 `0x9a2660` 将新指针与实际字节数写回局部栈变量；`0x98d680`
只返回字节数，没有把新指针返回给 caller。`jpeg_destroy` 析构自己登记的 pool，
没有登记或接管这个直接 malloc 的输出。不能仅在返回后判断超过原容量并拒绝
写卡，就认为此过程没有产生分配遗留。8K 输出须使用有明确失败出口的有界
destination，或者另一个具有独立资源管理的编码入口。

原厂自身具有明确的编码错误恢复出口：ctor 在 encoder `+0x388` 建立 error
对象、把 `error_exit` 设置为 `0x98cf08`，并在 `error+0xa8` 保存 encoder。
`0x98d8d8` 先执行 `_setjmp(encoder+8)`；`0x98cf44` 的错误出口执行
`longjmp(encoder+8,1)`，返回到 wrapper，随后 `0x98d8f4 → 0x98d62c`
析构 compressor 并返回零。仅在确认 exact encoder/vtable/入口为此 ABI 时，
本次有界输出可沿用该错误出口；callback 不能含需要 C++ 析构的对象。不能
简单把 `empty_output_buffer` 改为返回零，因为它表示暂停，原厂逐行循环可能
停在同一条 scanline 而永远无法结束。

这些结论证明了尺寸字段与错误路径的 ABI，不证明本版 RAW 渲染、8K 编码、
性能、拼接接缝或写卡已经通过设备测试。主机生成／解码 8K JPEG 也不能替代
原厂机内编码器的实际输出验收。

这一资源研究没有改变 RAW 格式、校准、Black Ref、卡路由或生产代码。
正常 4K 输出仍应保留原厂路径；8K 的失败不能扩大 JPEG Only 删除 RAW 的条件。
