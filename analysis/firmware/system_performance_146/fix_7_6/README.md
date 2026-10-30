# 7.6：应用性能修复与验证

本目录承接上一层的只读排查，记录实际进入7.6.0的修改。2026-10-24，无设备访问、刷写或GitHub发布。产品说明见[7.6](../../../../docs/RELEASE7.6.0.md)。

## 代码与生命周期

| 模块 | 实现 | 保留的边界 |
| --- | --- | --- |
| `stock_jpeg_decode_55_memory/file.c` | 有界增长的marker前缀读至SOS，独立读真实尾部EOI；仍交原libjpeg头解析和原EXIF解析 | 前后fstat、路径/卡guard、短读、取消、非软链接普通文件、100MiB上限及关闭不明隔离。大量APP元数据仍需要读取相应头部，不保证所有JPEG都只有4KiB |
| `double_exposure_gallery_78/gallery.cpp` | 同步RAII对象持有一次读取且已关闭的压缩文件，供metadata、thumbnail、可选preview使用 | 没有跨照片全局缓存。所有解码仍检查卡／node／目录，异常先释放文件副本再退出卡租约。各尺寸保持各自IDCT与采样，不改变缩略图锐度 |
| `stock_jpeg_decode_55_memory/decode.c` | 一条RGB扫描行后附横坐标表；每次解码计算一次 | 额外最多15KiB；结果、输出padding、ROI和完整熵解码要求不变 |
| `tether_jpeg_97/share146.inc` | 一个正在运行的IQP worker登记短期请求；card encoder完成时可复制交接 | 非零共同capture token＋node＋全部48字节policy＋20字节pose＋时间。copy在锁外；回锁复核请求代次。领取/退出即销毁，不保留空闲缓存 |
| `tether_jpeg_97/render.cpp` | 可选JPEG副本沿同一个allocate/free ABI，增加至多4KiB元数据余量，容量仍≤100MiB | 不借用native RGB／RAW／encoder；分配失败不改变卡保存，也不伪造IQP成功 |
| `double_exposure_display_74/display.c` | 预计算LCD最多800列、480行的原整数映射 | 5KiB栈表；完全沿用整数舍入，写前校验范围，alpha/遮罩优先级/源图不变；仍在原同步参考借用期间执行 |
| `cube_lut_133/core.cpp` | 三个RGB通道按相同浮点顺序并行 | 无fast-math或FMA contraction，无更粗LUT或新常驻色表；现有不可变模型引用、每张照片强度、LV alpha与JPEG处理顺序不变 |
| `melody_99/runtime.cpp`、`f4_video_clean_77/session.c` | 无任务阶段futex无限事件等待 | 先取得命令代次再检查状态；发布新命令/closing后递增并wake，防止睡眠交界丢命令。音乐播放分块和录像准备/录制/清理的超时不改；未知所有者Hold保留原路径 |

联机匹配项包括尺寸、裁切、透视俯仰/方向、LUT引用、光晕和颗粒种子。副本不带“卡保存成功”语义，可以与卡发布结果独立；IQP仍核原node/RAW/meta/payload与实际ACK。只有已有等待者才能收到；没有等待卡完成的新阻塞策略。生产中card与IQP worker各自串行，仅一份副本候选，退出清理，晚到分配不允许投递到新请求。单卡拍摄没有这个共享收益。

## 验证层级

- 正式主机：当前`tests/run_current.py`，新增流式读取、录像空闲与DE显示检查，以及JPEG副本生命周期测试。原RAW、Black Ref、DE/FA输入、保存/回放、单SD、双卡和调频测试继续执行。
- 实际文件与JPEG解码：`CODEC_COMPARE.json`，真实POSIX读取＋实际生产libjpeg解码。八类输入；新旧metadata结果一致，18组fit/crop对照（其中坏熵数据继续拒绝）。不是原厂渲染器或相机测试。
- 实际JPEG＋原厂对象替身：`GALLERY_COMPARE.json`，相同4000×3000/EXIF6测试图，metadata/fit/zoom的缩略图和预览哈希一致。一次“入库＋metadata＋额外fit请求”由5次完整打开变3次（头部探测＋两次完整读取），read调用1170→470。没有宣称完整熵解码次数已合并。
- SIMD：`LUT_COMPARE.json`，在33阶随机非线性色表及非默认DOMAIN上遍历全部RGB8组合，强度0/25/50/75/100均0字节差异；同机主机时间约减少9–10%。不把Mac时间当IQ4时间。
- 内存/未定义行为：`SANITIZERS.json`覆盖文件adapter、项目解码、DE显示、音乐及共享交接。第三方codec与旧参照对象未插桩，不能称完整第三方ASan覆盖。
- 构建：`OBJECT_CHANGES.json`相对7.5.20只有11只对象变化，199只不变，原始179处hooks和1669原指令窗口保留。安装包必须与两次完整源码构建相同，记录在发布目录。

真实IRQ、线程调度、相机卡I/O、功耗与整体拍摄时间仍待设备验证。没有触碰24MP原厂渲染算法、传感器/FPGA，原双RGB申请与短暂发布自旋仍是待测候选；这些不是本版已解决的事项。

## 复现

在完成合法依赖准备的工作区运行：

```sh
python3 tests/run_current.py
python3 tools/repro/build.py --jobs 4
```

正式runner包括`jpeg_probe_stream146`、`video_idle_session146`、`de_display_mapping146`、`jpeg_share_lifecycle146`及原有模块。实际codec和跨版本颜色对照脚本见本目录；baseline源码必须通过7.5.20 source lock中的SHA检查，不能用未确认旧文件作基准。生成的噪声JPEG和大中间文件只放build，不放入公开交付。

额外对照在macOS的复现顺序（需要系统clang、Python的Pillow与numpy；不联网、不接相机）：

```sh
python3 analysis/firmware/system_performance_146/fix_7_6/prepare.py
python3 analysis/firmware/system_performance_146/fix_7_6/compare_lut.py
python3 analysis/firmware/system_performance_146/fix_7_6/run_codec.py
python3 analysis/firmware/system_performance_146/fix_7_6/run_gallery.py
python3 analysis/firmware/system_performance_146/fix_7_6/sanitize.py
```

`BASELINE.json`绑定可从Git历史读取的源版本，并与7.5.20公开SOURCE_LOCK再次核对。`prepare.py`的额外压缩器对象只生成主机测试输入，不能替代固件原厂JPEG编码器或目标ABI检查。
