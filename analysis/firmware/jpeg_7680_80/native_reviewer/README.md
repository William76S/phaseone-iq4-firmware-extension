# 7680 JPEG renderer：原厂调用和候选边界

输入仅为本地提供的 `P1Linux_6.03.21.bin`，SHA-256 见 `hooks.json`。
`verify_native.py` 验证固定输入、12 个原始 BL 及有限 ABI 窗口；
`native_disassembly.txt` 只保留这些窗口。这里的结论属于静态分析与主机端口验证，
不是 8K 输出、拼缝、资源峰值或关机的实机验收。

* 原厂 `8e17c8(task,index)` 经 `4979d0` 借 IFM，然后由 `496ab0` /
  `48c394` 请求 ICE。`48c7d4` 将比例限制到 0.49。
* IFM 的两块 RGB 各为 66,739,712 字节；只改描述符会使 7680×5760
  的 132,710,400 字节 RGB 超过原缓冲。候选拥有自己的 RGB，原描述符不改。
* `963a28` 的 >0.5 缩放分支先建完整 RAW 的 RGBA/mono，再缩放；150MP
  中间图与 8K 输出已经超过 912,261,120 字节可用 arena，尚未计实际 RAW stride。
  候选使用四块偶数起点 RAW ROI、原厂 scale=1 渲染，再按全图坐标采样，
  不读取原厂 4K RGB 来放大。
* 矩形实际顺序是 **y,x,width,height**。消费者的普通请求 `+71=0` 在 ROI
  尾部加五像素。`917ad4` 的偶数对齐不移动候选的偶数起点；`9043c8`
  从 view region 首像素返回，越过对称 padding。各 stage 的镜头校正及
  demosaic 边界视觉一致性仍需实机检查。
* 节点 `+70` 是有符号整数角度。原厂正 90 度矩阵对应图像顺时针方向。
  候选接受 0/90/180/270/-90；其他角度拒绝。

队列提交前额外保留节点 `8c253c`、缓存 RAW `8c25c0` 和存在的 mono；
RAW getter 必须返回提交 request 的同一对象。fileloader `request+38` 的
独立租用尚未证明，因此该输入分支拒绝 8K；缓存不存在、源长边≤7680、
未知裁剪/角度等也拒绝。失败保留 RAW，既不降为 4K，也不进入原返回 7 的重试。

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

主机 fixture 用小尺寸端口核对全局采样、四块覆盖与旋转、源引用配对、
错误 view、资源/输入拒绝、超时前后迟到 consumer、foreign consumer、
真实双线程发布 fence、模拟原 setjmp landing 和非 8K 委托。
这些 fixture 不执行原厂 RAW renderer，也不能证明相机上的画质或耗时。
