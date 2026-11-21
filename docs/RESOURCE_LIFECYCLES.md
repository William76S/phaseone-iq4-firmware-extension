# 图像、任务与存储资源的生命周期

本页面向要修改 JPEG、两张叠加或录像的新开发者。它描述当前生产模块的资源所有权和完成顺序；当前版本由[发布清单](../tools/repro/release.json)确定，帮助判断一个指针能保存多久、失败后能否重试、什么时候可以释放或删除。它不是原厂完整架构图，也不是相机运行或恢复验收。

先用 [开发指南](DEVELOPMENT.md) 找到功能，再用 [recipes.json](../tools/repro/recipes.json) 确认实际编译成员。目录编号和函数后缀沿用研究阶段标识；不能据此推断旧目录里的同名实现仍生效。例如当前 H.264 实现是 `f4_video_clean_77/encoder.cpp`，虽然其接口仍名为 `iq4_h264_*_67`。

## 先分清四种身份

| 名称 | 谁持有／更新 | 它能证明什么 | 它不能证明什么 |
| --- | --- | --- | --- |
| 原厂照片节点、目录索引与 pending 位 | 原厂拍摄／图库服务，扩展受检查的连接代码观察或更新 | 待处理照片及 JPEG 待办位置 | 单独的索引、节点地址或 pending 位不能授权删 RAW；节点可能被回收复用。 |
| `Iq4NewRawTicket55.serial` | [RAW 收据](../tools/firmware/jpeg_only_retire_75/receipt.cpp) | 本次普通拍摄、原厂节点／元数据、输出策略和文件身份的组合 | JPEG 已经成功、所有卡已经发布、文件可以删除。 |
| 原厂卡请求 token | 原厂电源／存储服务；调用者持有自己注册的 client | 当前调用者的卡访问请求及对应的就绪状态 | token 不是整个存储系统的独占锁；不能释放其他 client 的请求。 |
| 扩展拥有的像素副本与借用标记 | 叠加 `Pair` 或录像 `Source` | 扩展分配的内存及当前借用者 | 原厂像素指针不会因为生成副本而延长生命周期；副本也不能替代拍摄身份。 |

`Hold` 表示不能证明所有权或清理结果，不能简单改成 Ready。已证明的普通失败与未知状态必须分别处理。直接清空状态字段虽然可能让按钮再次可用，却可能让旧 worker、原厂回调或卡请求仍引用已经释放的资源。

## JPEG：拍摄、待办、发布、RAW 清理

主要实现是 [storage_runtime.cpp](../tools/firmware/capture_capacity_70/storage_runtime.cpp) 和 [receipt.cpp](../tools/firmware/jpeg_only_retire_75/receipt.cpp)。存储计划由 [plan.c](../tools/firmware/stock_storage_router_55/plan.c) 计算。

```mermaid
flowchart TD
    A[原厂完成普通 RAW 拍摄] --> B[观察节点、拍摄编号与输出策略]
    B --> C[原厂写 RAW；JPEG 待办保留]
    C --> D[JPEG worker 校验目录、节点和卡路由]
    D --> E[借用原厂渲染服务，按所选尺寸处理]
    E -->|编码前返回 7，身份和清理仍成立| C
    E -->|取得 RGB| F[原厂 JPEG 编码器，质量 100]
    F --> G[依次保存并发布所有必需 JPEG]
    G --> H{结果与清理是否全部证明？}
    H -->|IIQ+JPEG| I[保留 RAW]
    H -->|JPEG Only 且成功| J[收据复核文件与图库；准确删除本次临时 RAW]
    H -->|失败或未知| K[保留 RAW；未知所有权进入 Hold]
```

这张图中的“RAW”仍经过原厂位深、校正、压缩和写卡处理。JPEG Only 不是绕过原厂 RAW 成像，而是成功保存 JPEG 后清理这一次拍摄的临时 RAW。

### 1. 普通拍摄的准入与收据

`iq4_new_raw_enqueue_55` 先检查拍摄管理器、节点、元数据、照片编号、黑参考相关字段、取消和原厂工具状态，再执行原厂 enqueue。新增记录不是拍摄成功证明；它只是允许后续工作识别这一次普通拍摄。原厂调用抛异常时，扩展撤销自己的记录并继续传播异常。

7.1.17起，无卡收据在原厂全部存储目标完成边界退出：先验证目录对象、索引和最终SD／XQD位，再标记准确照片对应的完成票据。每条收据拥有独立原子serial标记，锁争用时保留，串号复用后旧完成不能作用于新照片；仅尚未被worker领取、没有真实卡／文件／作用域占用的记录会退还。初次路由卡位为零不能作为完成证明，晚就绪的卡仍可能加入。独立IQP快照与任务不因此取消，真正JPEG pending不清零。见[无卡完成边界](../analysis/firmware/cardless_output_110/README.md)。

JPEG 工作使用保存于收据的格式与策略，而不是拍摄后重新猜当前菜单选择。RAW 文件被观察时，收据保存额外 FD、父目录 FD、device/inode、文件大小、修改时间以及原厂 writer 成功关闭的结果。仅 filename 相同不够。

7.5.11起，卡路由的一次性通知保存在带serial的原子标记中，文件完成使用预先保留的固定完成槽交接，锁竞争不会丢弃这两类事件。生产者发布状态2后移交FD所有权；收据锁持有者只接收完整状态2，按serial／epoch／照片身份接受或关闭跟踪FD。失效的旧照片不能将文件交给复用后的节点。文件仍在写入或等待交接时，活动查询保持忙碌，直到清理完成。[详细实现](../analysis/firmware/review_fixes_130/README.md)

收据 `Entry.state` 的当前数字含义可由以下函数核对：

| 状态 | 当前含义 | 主要入口 |
| --- | --- | --- |
| 0 | 空槽 | `releaseEntry` |
| 1 | 已准入、等待 JPEG 工作领取 | `iq4_new_raw_enqueue_55`、`iq4_new_raw_policy_55` |
| 2 | 被该 JPEG 工作领取 | `iq4_new_raw_acquire_55` |
| 3 | 收据完成／RAW 清理正在结束 | `iq4_new_raw_end_55` |
| 5 | 节点、epoch 等失效；已有工作不能再按原身份删除 | `invalidate`、`purge` |

`iq4_new_raw_retry_55` 只把满足条件的 2 退回 1，保留同一 `serial`。这不是创建一张新照片，也不关闭 FD 或删除文件。

7.6.1的卡到IQP结果复用只把共同照片token、node、时间/姿态和渲染策略作为成片身份。入队时jpeg_mask/raw_mask尚未解析，之后会随存储阶段改变；不得拿非零mask作为共享准入或把它当成发布成功。比较在本地副本忽略这两项，其余冻结字段保持精确；实际卡与IQP各自保留自己的确认和所有权。

### 2. JPEG 工作的持有范围

`Job::start` 领取扩展 `active` 状态，记录真实 worker TID，并核对 node/index/base。它从当前卡存在状态、原厂 RAW flags、已捕获策略计算 `job_plan`，再通过 `prepare_route` 调整原厂 JPEG source/output 连接。

注意三种不同编码：`source_card`／`primary_card` 用 **10=SD、11=XQD**；原厂照片 RAW flags 用 **2=XQD、4=SD**；存储计划 `jpeg_mask` 用 **bit0=SD、bit1=XQD**。收据边界显式转换这些 mask。新代码不要直接互换它们。

`leases_clear` 检查 JPEG 工作实际使用的四个 source/output client 位，不检查“全相机没有任何 client”。原厂回放仍可能正在占用图像渲染服务；不能通过改其 token 或强制释放来让 JPEG 成功。

`iq4_stock_jpeg_encode_write_01` 标记已经看见 RGB，再调用原厂 JPEG 编码器。RGB 和原厂 task 输出区是借用资源，不能存为下一次回调的长期指针。`publish_buffer` 完成所有必需卡的保存，`jpeg_published_mask` 才能与计划相等；卡内最终文件存在与图库登记是相关但不同的完成条件。

24MP扩展渲染另持有当前照片的node、RAW wrapper和mono wrapper，要求这两个现存槽仍对应准确引用、两份数据包已填入，且RAW blob和字节数有效。它们不是临时decoded view，也不是文件读取器。原厂请求可能同时带缓存与读取器；扩展只在自己的请求副本中选择已持有的缓存，原producer继续关闭并解锁独立持有的读取器。等待超时不能释放尚未完成消费者使用的输入或输出；24MP整幅输出必须等实际消费和延迟发布完成后才能归还。真正文件单来源仍未支持，因为loader的部分元数据是借用数组，不能仅复制RAW blob或浅复制loader。详见[来源与填包证据](../analysis/firmware/jpeg_7680_80/SOURCE_SELECTION.md)和[当前JPEG模块](../tools/firmware/jpeg_8k_80/README.md)。

### 3. 24MP 小倍率请求与完成边界

当前24MP模式使用一次完整RAW ROI，接原厂倍率≤0.5的处理分支。普通生产仅4K/24MP（值0/2），8K已退役，历史实现/冻结证据保留。目标长边5660，源长边至少11320；14204×10652的151MP来源对应5660×4245输出。原厂低倍率stage构造入口是`0x90ac10`，vtable为`0xdc6020`，处理graph入口为`0x916fa8`。这些地址只适用于已绑定哈希的精确原件，不能迁移到另一固件。

扩展独立持有packed RGB与mono输出，不把原厂固定IFM缓冲的描述符虚报成更大容量。完整RAW仍可能解码为较大的内部视图；渲染前用实际reader的full/crop/active尺寸估算decoded view，再用较小输出尺寸作工作区准入。每扩边输出像素20字节加64 MiB余量的预算是保守预检，**不是实测内存峰值，也不是所有graph border的证明**。原厂OOM日志连接和实际view的格式、指针、stride、区域与字节边界仍必须全部成立。

队列入参和完成结果不是同一个矩形合同。原厂consumer会将Request `+18/+1c`写成`int(float32(copied_output_extent / scale))`；上述来源提交14204×10652，但成功完成为14204×10653。因此入队仍核对准确RAW ROI，成功回调另核对准确float32反算值，不能用放宽范围来掩盖差异。

只要consumer TID、generation和result property确认结果属于当前扩展任务，就必须先认领它，再检查几何。成功、OOM清空view后的零尺寸、早期失败保留的原始矩形，以及畸形结果，都不得提前委托原厂publisher而唤醒producer。失败须标记取消、保留首个原因，并等整个consumer退出后才完成通知及归还RAW/mono引用。私有Request省略已持有缓存之外的file loader，不改变producer独立持有读取器的正常关闭和解锁。

7.0.10的24MP像素搬运在完整验证region、extent、stride、输出容量及不重叠后，采用有界NEON提取每四字节像素byte1/2/3，mono只复制有效行。无旋转结果只有在完整consumer退出、请求成功和完整覆盖成立后交换独立RGB描述符/像素所有权，省去最终RGB复制；旋转继续有界方向转换，不走交换捷径。原厂4Kpacker、RAW解码、校准、Black Ref、native processing和质量100保持。超时或迟到消费者仍持有其原始输出资源，不能用交换技巧提前归还。

4K耗时通过准确新拍普通收据与匹配原厂job只读跟踪producer、dequeue、consumer及完成边界；不改Request、Settings、原厂像素/结果或引用。回放/foreign/不匹配任务排除，最近普通4K/24MP测量冻结mode。13行新增RGB/灰度转换（RGB/mono packing），属于渲染子项；原厂4K打包未独立观测的零值不证明无打包。

原厂小倍率合同见[原件分析](../analysis/firmware/jpeg_24_native_81/README.md)；上述优化的历史静态、链接ABI与主机结果见[7.0.10验证](verification_7.0.10/README.md)，当前验证入口见[STATUS](../STATUS.md)。主机覆盖完成矩形、四旋转、预算、OOM、失败fence、晚到、packing字节/边界及4K计时身份，但不执行原厂像素算法。7.0.9用户报告24MP能跑属于旧版；本版图像、速度与持久验收仍待设备确认。

### 4. 只有一类繁忙可以重试

立即进入回放会和 JPEG 使用同一个原厂 IFM 渲染服务。从7.0.2引入并保留至本版的重试只接受已定位的原厂4K路径在进入 RGB 编码前返回 **7**，并同时要求：

- 原厂调用位置是受检查的 4K 路径；没有进入 Hold。
- 未看见 RGB、未开始叠加的 RGB worker、未发布任何 JPEG。
- 同一收据存在；JPEG source/output 请求已释放。
- node/index/base 和收据中的元数据、epoch、输出策略、目录身份仍成立。

成功回退收据后保留原厂 `pending256` 待办，由原厂已有 dispatcher／定时器重新发现。没有新增线程或忙等。返回8、已经看见RGB、部分发布、身份改变、释放不明确均不进入此重试。调用链证据见 [重试说明](../tools/firmware/jpeg_replay_retry_79/README.md) 和 [27条原指令验证](verification_7.0.2/NATIVE_JPEG_RETRY.json)。

### 7.6.5：已完成JPEG的延期收尾

收据publication/end的`IQ4_NEW_RAW_BUSY154=-2`只表示争锁，需要保留原ticket并在串行JPEG线程重试。0或-1仍是无效/未知状态。worker active=4保留原照片上下文，此时新任务返回原厂可重试7；等待入口在确认current task后恢复上下文，只做剩余收尾。已做过的文件处理使用retire_ready/result，不再次删除RAW。不通过重做JPEG或清全局pending来“解锁”。

### 5. 删除 RAW 是最后一步

`retire_raw_ticket` 将 JPEG 发布 mask 交给收据，并要求原厂 JPEG 租用已经清理。`iq4_new_raw_end_55` 仅在 JPEG Only、工作成功、全部必需 JPEG 已发布、原厂目录身份仍成立时进入 `cleanupFile`。

清理再次核对 held FD 与父目录中的准确 inode、size、mtime 和单链接普通文件条件。它用无覆盖 rename 将该目录项隔离到有限的隐藏名称，核对后才 unlink 并同步目录；不覆盖、采用或删除之前留下的同名隔离文件。Archive 还须证明原厂异步备份 client 已静止。文件或图库身份不成立时保留 RAW，而不是按 `.IIQ` 后缀扫删。

RAW 清理、同名照片删除、JPEG 回放登记是三条不同路径。修改其中一条时分别检查 [配对删除](../tools/firmware/jpeg_pair_delete_61/) 与 [回放登记](../tools/firmware/double_exposure_gallery_78/gallery.cpp)，不要用回放列表里看不到文件作为磁盘删除证明。

## 两张叠加：显示副本与合成副本

这项功能是两张照片的参考叠加／JPEG 合成，与原厂 Dual EXP 的 RAW 多次曝光融合不同。入口来自上述普通拍摄准入，以及 [原厂预览和 ready 连接](../tools/firmware/double_exposure_capture_74/native.cpp)；核心在 [core.cpp](../tools/firmware/double_exposure_core_75/core.cpp)。

```mermaid
flowchart LR
    A[第一张普通拍摄] --> B[复制小预览；第一张 ready 后显示]
    B --> C[第二张普通拍摄]
    C --> D[第二张 ready；关闭本轮 LV 参考]
    A -->|允许保存且有匹配 JPEG 收据| E[复制第一张所选4K/24MP RGB]
    C -->|同尺寸、身份和首张成功成立| F[第二张 RGB 与首张副本混合]
    E --> F
    F --> G[借出合成 RGB给同步 JPEG 编码]
    G --> H[发布合成 JPEG；end_worker 归还借用并释放]
```

| 资源 | 所有者与有效期 | 释放条件 |
| --- | --- | --- |
| 原厂小预览 RGB | 仅在原厂预览回调中借用 | 回调结束前复制；不把原指针存进 `Pair`。 |
| `Pair.preview` | 核心分配的首张参考副本，最大单次输入 921,600 字节 | 第二张 ready、取消或禁用后；复制尚在进行时由 `preview_lease` 阻止释放。 |
| `Pair.full` | 核心分配的首张4K/24MP RGB；所有pair总预算72,080,100字节 | 正常结束或取消后，且 `full_lease` 已归还。 |
| 合成 RGB 输出指针 | 仍属于 `Pair.full`，同步借给 JPEG 编码 | `iq4_de_capture_end_worker_74` 归还 `full_lease`；不能在编码中途 free。 |

核心最多四个 `Pair`，每个带 epoch、照片编号、node/index、ticket、generation、格式和 JPEG mask。7.0.26起，普通JPEG选择24MP时直接复制首张5660×4245 RGB，第二张借用同尺寸RGB，在首张自有副本内混合。不会修改两张普通JPEG输入，不额外渲染RAW，也不缩到4K再放大。全局预算可容纳一张24MP或两张4K副本，不随四个pair槽翻倍；小预览与100MiB编码输出另有上限。首张普通JPEG工作成功结束后，第二张才允许混合；手动 All 导出、单独回放或只靠目录索引不允许加入两张配对。

核心在复制／混合／同步编码前设置 lease 并放开自己的状态锁，完成后重新领取锁核对取消与 epoch。取消时仍有借用就先标记，不直接释放借出内存。UI 参考绘制在受控访问中读取 `Pair.preview`；访问者不得再次调用核心或原厂服务。新 UI callback 不能在此加入文件 I/O、等待 worker 或原厂渲染调用。

IIQ Only 仍可参考叠加，`normalize_output` 会强制关闭合成 JPEG，释放没有借出的 full 副本。已经复制、ready 的参考可以在原厂 RAW 节点回收后保留：`detach_guide` 去除原节点依赖，留下扩展自有 preview；这不会延长原厂 RAW 生命周期，也不会授权 JPEG 或 RAW 删除。保存合成时仍需完整的正向收据身份。

录像模式与叠加互斥；核心观察到 Video 开启会禁用并取消自己的 pair。Ratio Mask 决定最终显示构图区域，参考叠加在该显示区域内绘制。显示顺序不得反过来改变原厂 RGB、普通 JPEG 或视频帧。

## 录像：UI 发请求，worker 编码，UI 归还卡请求

7.6.1将“录制会话空闲”与“控制事务完成”分开。模式开启、等待新尺寸帧、恢复普通LV或等待拍摄准入仍需要200ms控制事件；原UI线程通过`iq4_f4_session_control_active_on_ui_146`发布原子需求，值改变才唤醒worker。只有模式关闭、无事务且会话空闲才能无限等待。不能仅因C_IDLE/W_IDLE就去掉定时推进，也不能只改等待条件而忘记唤醒已睡眠线程。

当前生产代码为 [control.c](../tools/firmware/f4_video_clean_77/control.c)、[source.c](../tools/firmware/f4_video_clean_77/source.c)、[session.c](../tools/firmware/f4_video_clean_77/session.c)、[worker.c](../tools/firmware/f4_video_clean_77/worker.c) 和 [encoder.cpp](../tools/firmware/f4_video_clean_77/encoder.cpp)。

```mermaid
sequenceDiagram
    participant K as 屏幕／实体快门
    participant U as 原厂 UI queue
    participant S as 源帧 Observer
    participant W as 录像 worker
    participant C as 原厂卡服务
    K->>U: 发布有界快门请求
    U->>C: 申请当前录像卡；poll 等待就绪
    U->>W: prepare 文件与编码器
    W->>U: 原厂 ControlEvent 通知已准备
    U->>S: 开始接受匹配尺寸的源帧
    loop 每个真实新帧
        S->>S: 原厂 lock、复制到扩展槽、验证 unlock
        S->>W: 发布复制槽
        W->>W: claim、RGB转I420、H.264编码、release槽、写MP4
    end
    K->>U: 请求停止
    U->>S: 停止接受并解除源帧订阅
    W->>W: 排空／归还槽；验证 source fence
    W->>W: 关闭编码器；完成文件、验证并发布
    W->>C: 关闭已持有目录FD
    W->>U: ControlEvent 通知完成
    U->>C: 验证 fence后归还原厂卡请求
    U->>U: 释放扩展 activity lease；回到 Idle
```

图中为正常成功路径。准备取消、文件失败和未知状态各有自己的分支，不能直接跳到最后三步。

### 源帧与复制槽

`sample` 在原厂 UI 通知内校验实际 access/engine/client、槽编号、像素尺寸、RGB component map、软件帧编号和单调完成时间。原厂已被 UI 留用的 Surface 不会被抢走。成功 lock 后，只在该借用范围内复制；不进行分配、编码、写卡、等待或 UI 操作。

扩展初始化时分配两个 8 MiB RGB 槽、16 MiB packet 区和独立 64 KiB 文件检查 scratch。必须先验证原厂 paired unlock 成功，再把槽标记为可领取；解锁未知时即使已经复制，也不向 worker 发布。

扩展槽状态为 **0 空闲 → 2 已发布 → 3 worker借用 → 0 空闲**，由同一个 worker TID 通过 slot/generation 验证领取与归还。队列满时丢弃本次源帧，不阻塞原厂 LV；重复或倒退软件帧编号不编码。观测时间和丢帧不能用重复帧或标称容器 fps 补齐。

`iq4_f4_source_fence_02` 要求不再接受、订阅已解除、回调不在运行、所有复制槽都已归还。仅 worker 停止或按钮变灰不等于满足 fence。

### 编码器、文件与卡

OpenH264 context 与 I420/reference 内存由录像 worker 持有，跨帧保留。每帧 RGB 先转换到编码器自有 I420，再同步编码；源复制槽归还后，才用独立 packet buffer 写 MP4。编码器异常或 `Uninitialize` 结果未知会保留 poisoned/Hold 状态，不能开放第二个编码器。

卡的连接在 [movie_binding.c](../tools/firmware/f4_start_repair_05/movie_binding.c) 和 [card.c](../tools/firmware/f4_card_acquire_64/card.c)。UI 注册并申请自己的原厂 client，保存真实 mount、目录和文件系统身份；worker 文件操作持续复核身份。路径字符串仍存在不代表拔卡／换卡后仍访问同一设备。等待卡超过六秒时，只有原厂请求被证明成功取消才能作为可重试的普通拒绝。

[movie.c](../tools/firmware/f4_h264_mp4_67/movie.c) 使用独占 `.part`，持续核对 FD/目录项身份和写入字节。成功停止时封口、同步、关闭写FD、重新打开检查结构及完整文件哈希，关闭读FD后无覆盖发布 `LV-….MP4` 并同步目录。有限文件失败保留 partial，不自动假装成完整视频；卡、FD、close 或发布结果未知进入 Hold。

`session.c` 要先证明源帧 fence、关闭 worker 编码器、完成文件并关闭目录，随后经原厂 ControlEvent 让 UI 释放卡请求。`control.c` 最后核对实际 session 释放和 source fence，才归还扩展 activity lease。worker 不能代 UI 归还原厂 client，也不能等待 UI 线程上的 join。

录像对象、Observer 和一个 session worker 在进程内长期存在，按次录制创建／结束文件和编码器。原厂队列可能持有 Observer 引用，不能在退出页面时随手销毁这些对象。

部分类型和函数仍沿用 `Iq4Mkv`、`iq4_mkv_*` 名字，但当前包装与文件检查走 H.264 **MP4**。先看实际生产源码和 recipe，再决定改名或接入；类型名不是当前文件格式的证据。

## 跨功能边界与不能假设的锁

- JPEG 的 `active`／worker TID、收据的 `lock`、叠加的 `state.lock`、录像的 `activity` 以及原厂卡 client 是不同的保护范围。没有一把覆盖整个相机的“扩展总锁”。
- [native_activity_01](../tools/firmware/native_activity_01/activity.c) 定义 JPEG 与 MOVIE actor，但当前生产源码中 `iq4_activity_try_01` 的调用者是录像 controller；JPEG storage worker 使用自己的状态与原厂 token。不能认为取得 activity lease 就已和所有 JPEG 工作互斥。
- 回放补登记利用 JPEG worker 空闲时间；录像模式下不执行冷启动补扫。它不新增扫描线程，也不通过修改 pending 完成拍摄任务。7.0.16起，已验证JPEG任务在无待办时也使用最长600ms的原厂等待，避免后到卡请求困在无限等待；无待办时不扫描或租用卡，真实队列事件原样交给原厂。已验证同名JPEG可补原IIQ记录的JPEG存在位，不改变RAW存在位或采用其RAW节点作为JPEG解码节点。入口为 `iq4_de_replay_wait_77`，实现见 [gallery.cpp](../tools/firmware/double_exposure_gallery_78/gallery.cpp)。
- 收据和图库的状态锁没有一套可随意推广的全局锁顺序。收据 retry 复制身份、解锁进行目录核对、再锁内复核；图库 pending guard 不跨卡等待、编解码、原厂 mutex、同步属性回调或 lease 清理。新调用应逐个检查 callback／异常是否可能重入，不从“这里已有一个锁”推导可再调用原厂接口。
- UI 控件构造、页面切换和原厂 MessageDialog 只在验证过的 UI queue/TID 执行。物理键线程和 worker 发送事件；不能直接改 UI。格式耦合实现与静态证据见 [capture_mode_coupling_79](../tools/firmware/capture_mode_coupling_79/README.md)。

## RAW、Black Ref 与 Capture One 边界

Black Ref、校准、未知拍摄类型和取消节点不得进入普通 JPEG Only 删除或两张配对。分类准入、节点失效和 metadata 校验缺一不可；只检查文件扩展名、当前相机菜单或“RAW已经存在”不够。[Black Ref 主机用例](../tools/firmware/raw_safety_70/test_black_ref.cpp) 检查分类／排除，不是实际黑参考拍摄、动态范围或传感器时序验收。

原厂 Frame Averaging／Dual EXP 与 JPEG Only 的联动使用稳定输出快照，覆盖已定位的机内页面与开始事件，Black Ref 保留原厂派发。7.1.17起读取经类型验证、两次一致的输出模式；无卡联机也能确定已选JPEG Only，未初始化或不一致仍为未知。未知外部SDK或维修通道不在已覆盖声明内。

普通新拍JPEG自7.0.28起接入原厂IQP联机路径。卡与联机复用拍摄入队时冻结的格式／尺寸／透视快照；联机渲染持有准确RAW缓存，不要求先写出卡上的IIQ。它使用独立编码器并与卡渲染串行取得原厂IFM，输出和传输上下文有各自生命周期。有效快照缺失时停止该照片传输，JPEG Only失败不擅自改发IIQ。具体资源、异常和ACK边界见[tether_jpeg_97](../tools/firmware/tether_jpeg_97/README.md)。

IQP ACK仅证明原厂队列接收；卡发布和Capture One实际保存必须分别确认，联机结果不能扩大临时RAW删除条件。7.0.28一次空命名模板的4K IIQ+JPEG自动保存／显示通过，原非空模板仍错误改后缀。JPEG Only、24MP、无卡、连续传输和断线恢复尚未实机验收；未传出的无卡照片可能仅在RAM中。独立DE合成图联机发送与相机USB枚举历史单独JPG仍未接入。

## 改动时需要哪些证明

先运行 [当前主机入口](../tests/run_current.py)，用 [current_host_cases.json](../tests/current_host_cases.json) 找到 JPEG worker、receipt、叠加争用、格式门控、Black Ref 和图库场景。7.1.3的45组正式主机清单及[对应生成结果](verification_7.1.3/CURRENT_HOST_TESTS.json)包含24MP打包/工作/失败、4K只读计时、旧配置只读归一和后续保存场景，只证明本版所列源码与替身端口；7.0.2的[18组历史结果](verification_7.0.2/CURRENT_HOST_TESTS.json)不代替当前检查。录像模块还保留 `f4_video_clean_77/test_session.c`、`test_control.c`、`test_worker.cpp` 等专门用例，不能据当前入口的通过数量推断它们全部运行；改录像时应检查并补入需要的用例。

每个新增资源都应能回答五件事：谁创建、谁借用、谁归还、失败后是谁持有、哪个证据允许重试或释放。测试至少区分卡忙与卡失效、编码前忙与部分发布、buffer复制与原指针借用、普通照片与Black Ref、正常停止与清理未知；精确版本的设备测试仍是独立阶段。

## 普通JPEG俯仰校正（7.0.23）

每张普通拍摄的原厂metadata pitch与开关/焦距冻结在既有32槽收据中，沿serial/epoch/node/index验证取得，重试保留快照。无额外相机控制或元数据写入。原厂RGB完成后，可选分配最大72080100字节独立RGB24，按俯仰投影双线性采样，逐16行复核写卡身份；源只读。输出在同步原厂编码/发布调用结束或异常时释放，卡租约不新增。失败保RAW，旧图无收据不按当前角度处理；DE参考和合成继续原RGB。当前传感器/方向/内存及实机边界见[perspective模块](../tools/firmware/perspective_90/README.md)。

## LUT：导入表与每张照片的引用

7.5.13的`cube_lut_133`不新建线程。UI发布卡号请求，既有JPEG空闲worker持性能租约，取得gallery卡租约后读取根目录`LUT.cube`，验证普通文件、长度、身份与完整内容；关闭文件和归还卡请求后才发布新的表。取消与发布由短锁串行，读取、解析和图像处理不持该锁。没有新增卡／闪存写入。

活动表持一个引用，普通拍摄入队取得带强度的不可变key，卡收据与IQP记录分别保留。卡收据结束、节点失效及IQP工作退出分别释放自己持有的引用。临时复制policy本身不增加引用；其使用必须被拥有该引用的收据或worker作用域覆盖。清理与重试不得提前释放仍在使用的表。八个表槽只限制同时在用的不同表；槽耗尽拒绝替换，不逐出旧照片需要的表。

卡与联机的处理次序是透视校正、裁切、LUT、JPEG编码；LUT复用私有裁切缓冲，或新建独立RGB副本。普通JPEG原厂RGB及两张合成的原始参考不被改写。最终合成按第二张的LUT处理一次。LV在参考叠加之后、遮罩和UI之前处理已验证的LCD写入区，保持alpha和原始源帧；视频源不受影响。JPEG回放直接解码已保存颜色，不查询活动LUT；原厂RAW预览仍是RAW预览。

## LUT 库和持久化（7.5.16）

`cube_lut_133/import.cpp` 在原空闲JPEG worker申请原厂卡租约，枚举卡上LUT目录，归还租约后再发布列表。每个可点条目带列表代数；旧条目或文件身份改变会拒绝导入。模型先解析并在八槽注册表预留引用，再写私有缓存和配置；提交完成后一次切换当前模型／强度／范围。拍摄收据仍独立持有旧模型，不能从当前菜单反查正在处理照片的色表。

`store139.inc` 从7.5.17起的三个缓存槽和current/backup配置相互绑定长度及摘要；新导入不覆盖当前已提交配置所引用的缓存。已确认损坏的私有普通记录按准确身份保留到不覆盖的隔离文件；符号链接、多链接及不确定I/O拒绝更改。模式／强度更改只写配置。成功显示前完成文件与目录同步；同步出错报告未确认，不能推断磁盘毫无变化。启动只读取，能恢复前份时明确报告，否则保持LUT关闭。
