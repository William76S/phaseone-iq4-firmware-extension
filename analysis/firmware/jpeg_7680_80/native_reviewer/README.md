# 7680 JPEG renderer：原厂调用和候选边界

输入仅为本地提供的 `P1Linux_6.03.21.bin`，SHA-256 见 `hooks.json`。
`verify_native.py` 当前验证固定输入、16 个原始 BL、123 个有限 ABI 窗口
（15,836 字节），以及 29 条请求 ID、矩形、角度、标志及取整指令检查、
35 条来源选择、双包准入、租用及清理指令检查和 31 条工作区分配、33 条整段计时ABI检查。
`hooks.json` 是当前窗口清单，有限反汇编应与所查看版本的清单核对。
这里的结论属于静态分析与主机端口验证，
不是 8K 输出、拼缝、资源峰值或关机的实机验收。

`verify_native.py --linked-user PATH --link-report LINK_REPORT.json` 还会按
实际 ELF load 映射和该报告的桥函数地址，逐 64 字节模拟运行时 pins。
它要求 live hook 为精确的直接 BL，只把本模块的 16 个 hook 还原成原指令；
窗口内其他未知改动仍会失败。这个检查验证链接产物，不能证明设备上的
读取服务或运行状态。

* 原厂 `8e17c8(task,index)` 经 `4979d0` 借 IFM，然后由 `496ab0` /
  `48c394` 请求 ICE。`48c7d4` 将比例限制到 0.49。
* IFM 的两块 RGB 各为 66,739,712 字节；只改描述符会使 7680×5760
  的 132,710,400 字节 RGB 超过原缓冲。候选拥有自己的 RGB，原描述符不改。
* `963a28` 的 >0.5 缩放分支先建完整 RAW 的 RGBA/mono，再缩放；150MP
  中间图与 8K 输出已经超过 912,261,120 字节可用 arena，尚未计实际 RAW stride。
  7.0.7 候选使用 4×4 共16块偶数起点 RAW ROI、原厂 scale=1 渲染，再按全图坐标采样，
  不读取原厂 4K RGB 来放大。
* **Request 的矩形是 x,y,width,height；Settings 和 derived ROI 是
  y,x,width,height。** `7b7b58..7b7b64` 保存 Request 两个坐标，
  `7b7dc0..7b7e04` 交换后构造 Settings 的 public rectangle。
  消费者的普通请求 `+71=0` 在 ROI 尾部加五像素；`982498` 再加
  半像素偏移，对下界 floor、上界 ceil，并按 active dimensions 裁剪，
  因此内部块通常是尾部加六，贴右/底边的块裁为剩余宽高。
  `917ad4` 的偶数对齐不移动候选的偶数起点；`9043c8`
  从 view region 首像素返回，越过对称 padding。各 stage 的镜头校正及
  demosaic 边界视觉一致性仍需实机检查。
* 节点 `+70` 是有符号整数角度。原厂正 90 度矩阵对应图像顺时针方向。
  `48c88c..48c894` 用 signed conversion 直接写 Request `+24`，保留 -90，
  不把输入角度改成 270。候选接受 0/90/180/270/-90；其他角度拒绝。

7.0.6 已取得可严格解码的 7680×5760 原始 JPEG，但约79.86%像素为黑，
像素布局与旧1600×1200 RGBA/mono工作区被按新的大图stride读取高度吻合；
这不是设备成功验收，见[像素分析](../PIXEL_CORRUPTION.md)。7.0.7 改为16块，
以32字节/扩边像素加真实decoded RAW及64 MiB余量作保守预检，并新增
`91af0c → 74654c` 原厂内存不足日志连接点。

原厂 `919d58` 返回 **void**。它在 `919e54` 等位置先更新输出视图描述符，
再在 `919f08` 或 `91aef0` 检查总容量；失败时调用 `91af0c` 记录
`P1::IC::CRawProcessor::Run:: Out of memory`，然后清理返回。
`964860` 的调用者并不检查结果，继续走外层完成路径。因此必须检测该明确
失败，不能把 `w0` 当bool，也不能仅以视图范围合法认定像素已重算。
多阶段时另有两份format 3、每像素6字节的中间图，原先5字节估算不足。
新增31项指令检查覆盖分配、对齐、格式表、容量分支及日志ABI，详细算式见
[工作区失败分析](../WORKSPACE_FAILURE.md)。尚未捕获该次设备OOM日志，
所以这是静态机制解释而非已实测确认的唯一根因。用户报告7.0.7图像已纠正，
独立硬件回归仍待验；7.0.8计时待设备读数。

原厂 `48c89c → 48da44` 从节点 `+dc` 取得照片 ID，写 Request `+28`。
`8c2294..8c22b4` 表明这个 ID 来自递增计数器，不能等同 catalog index；
ID 为零也合法。catalog index 仍用于找节点和 IFM dispatch。

原厂在 `48c674..48c6d8` 先用 `457cf0` 构造 24 字节全幅矩形，再用
`487e98(rect,node,1)` 变换。后者通过 AArch64 `x8` 返回 24 字节结构，
同时修改自己的输入矩形。`464658` 取 inclusive endpoint（起点+尺寸−1），
`487ccc` 写回 transformed max−min，没有再加一；零角全幅请求因而是
width−1、height−1。7.0.5 使用私有栈矩形调用同一 helper，准确比较原请求，
随后才将私有 Request 改成 RAW tile。`457ca4` 只恢复 vtable；这里不调用
会释放对象的 deleting destructor `457cc8`。

普通请求的 `+70/+71` 在 `48e5b4` 构造时均为零，`48c394` 不改这两字段，
`48ed70` 复制时保留它们。7.0.4 曾将照片 ID 当 catalog index、将原全幅
请求尺寸当完整节点宽高，并把私有 Request 按 Y,X 写入；这些假设与上述
原厂接口不符，均已在 7.0.5 的请求接线中修正。状态 9/detail 6 是共用拒绝
状态，不单凭这个显示断言设备究竟先触发了哪一项比较。

`495094(raw)` 在 `4950a0` 返回 `raw+40` 的 **RAW 数据包**，并非
`922170` 的 decoded CImageBuffer。原厂消费者在 `7b7960..7b7978` 复制
包 `+10` 的 metadata vector；`7b7904` 则读取同一包 `+2d88c` 的 native
reader selector。此字段不能当作节点 `+dc` 的 Request 照片 ID。
因此把包 `+14/+50` 当高度与行跨度读取是错误的对象布局。7.0.3 的 begin
前置检查采用了这个读法，足以误拒有效 RAW；其主机替身把这些字段人为
填成高度与跨度，未覆盖真实包布局。状态 9 本身仍不能定位设备上的首个
拒绝分支，不能据此声称硬件不支持 7680。

原厂 `963d28` 经 `9227b0` 在自己栈 `sp+360` 构造真正的 decoded view；
`963d58..963d60` 才把这个临时 view 交给 `9222d0` 计算高度乘行跨度。
7.0.4 修正使用已由 `7b7a54 → 960478` 初始化的 `renderer+1a8` reader，
分别读取 tags `108/109` 的 full width/height、`10c/10d` 的 active dimensions
和 `10a/10b` 的 crop x/y。`922818..922868` 固定 decoded samples 为 16 bit；
`922170` 根据 `max(full, crop+active)` 和 32 字节行对齐构造实际像素范围。
预算不能使用 IIQ 文件压缩大小或 RAW 包里恰好同偏移的字段。

队列提交前额外保留节点 `8c253c`、缓存 RAW `8c25c0` 和 mono `8c2750`。
当前缓存桥接要求节点原有 `+88/+90` 两个 slot，保留后仍为同一对象，
`495094/4950ac` 返回两个实际数据包，RAW 数据包还具有非空 blob。
wrapper 非空不能证明缓存就绪：原厂 pool getter 可为原本空的 slot 取得
空闲 wrapper；`48d940` 也只检查 `node+88`，不检查其数据包。

原厂 `48c394` 独立取得 fileloader 和缓存 RAW，可以同时将它们写入
Request `+38/+40`；消费者 `7b74ec..7b77f4` 优先选择 fileloader。
7.0.5 曾一律拒绝非空 `+38`，因此即使完整缓存与文件来源同时存在，
也可能显示「8K 文件来源未接通」。当前接线先核对原请求 `+40` 的准确
RAW 身份及已持有的双包缓存，再只将私有 Request 副本的 `+38` 清零，
选择原厂缓存分支。原厂生产者仍依据自己的 `sp+380` 局部变量，在
`48cb34..48cb60` 关闭并解锁原读取器，不依赖这个私有 Request 字段。
该桥接支持 cache-only 和具有完整缓存的 BOTH 来源；它没有接通 file-only，
也不把空数据包改成成功。fileloader 的独立生命周期仍未证明。

缓存不存在、源长边≤7680、未知裁剪/角度等仍拒绝。失败保留 RAW，
既不降为 4K，也不进入原返回 7 的重试。

每块使用独立 abort byte。`7b78c4`/`7b8308` 先保存结果；`7b672c` 包装
整个 `7b749c`，等原函数返回或完成异常展开以后，才允许原结果发布。
发布仍在进行时，producer 的 wait/end 等待精确 completion phase；
超时在销毁原 observer 前先禁止发布。迟到结果不会唤醒下一张普通 JPEG。

原厂两轮内层等待在这个候选下各最多 60 秒；超时不是 join。未被消费的
request 仍可能持有私有 tile/mono 指针，所以模块保留一组有上限的缓冲和
源引用直到整 consumer 完成；未完成时拒绝第二个 8K 工作。它不持卡请求、
IFM 锁或普通 JPEG pending 位。永远没有 dequeue 的情形只能在进程结束时
回收；关机、取消和内存峰值仍属实机验收项目。

JPEG 编码继续走已验证的原厂 `98d8a8` public wrapper。该 wrapper 对
`encoder+8` 建立 `_setjmp`；`98cf08` error_exit 调用 `longjmp` 回此 landing，
销毁 compressor 并返回 count 0。`98d700` 的 memdest hook 仅给普通 8K、
同 owner、同 encoder 和 inline `task+1f8` 100MiB 输出安装 bounded empty callback。
溢出用原错误路径拒绝，没有 throw、扩容、临时 RAII 或 suspension 返回。
原 4K 和叠加 JPEG 的独立输出缓冲继续原委托。

主机 fixture 用小尺寸端口核对全局采样、16块覆盖与旋转、源引用配对、
错误 view、资源/输入拒绝、超时前后迟到 consumer、foreign consumer、
真实双线程发布 fence、模拟原 setjmp landing 和非 8K 委托。
RAW 包、metadata reader 和临时像素 view 使用独立替身；包的 `+14/+50`
填入不合法的视图数值，成功用例要求没有读取这两个错误字段。
请求替身把照片 ID 4242 与 catalog index 42 分开，另测合法 ID 0；
零角原全幅矩形为 15×11，而节点为 16×12。它执行真实的 X,Y→Y,X
转换与零角半像素 floor/ceil/clamp 模型，覆盖内部及末端尺寸，
拒绝错误照片 ID、未变换全幅尺寸和错误角度。旋转端口验证输出覆盖和
有符号输入角度；其模拟矩形不能替代原厂 portrait 浮点变换的实机检查。
相同新 fixture 对旧提交 `aa21e1867a94f6647d717ee42ffc0f3ca98eb252`
源码在第一张渲染成功断言处失败；当前源码通过。
7.0.7 fixture 另模拟原厂已更新描述符却记录OOM、仍返回外层成功的情形，
要求扩展拒绝发布，且非本任务的日志继续原委托、不污染当前任务。
这些 fixture 不执行原厂 RAW renderer，也不能证明相机上的画质或耗时。

## 7.0.8 整段耗时接口

新增963d28→9227b0解码、964860→919d58处理、963c40→966350缓存三处原始BL检查。解码通过x8返回96字节视图，18参数含80字节栈参数；处理void9参数，缓存第二参uint32。生产编译桥另由AArch64反汇编核对，不仅依赖主机ABI。只计当前8K消费代次，不改数据/设置；解码耗时包含等待，次数不证明完整RAW重解压。用户7.0.7报告纠正图像但慢，7.0.8计时仍待实机。范围及读法见[计时说明](../../../../docs/JPEG_8K_TIMING.md)。
