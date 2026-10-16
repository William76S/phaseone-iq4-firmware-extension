# 7.5 透视校正：拍摄角度来源核查

2026-10-17。仅离线核查，没有连接相机，没有改动透视校正生产逻辑、RAW 或 Black Ref。

**当前实现使用对应照片的原厂拍摄元数据，不会在 JPEG 处理开始时重新读取当前 LV 倾角。** 更精确地说，原厂在拍摄准备阶段保存姿态，然后执行拍摄计划；它不是已经证实与机械快门接点或某一行传感器曝光精确同步的姿态采样。

## 从姿态到照片

绑定的原厂 User 为 6.03.21，11874544 bytes，SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。

| 环节 | 精确边界与含义 |
| --- | --- |
| 原厂保存姿态 | 拍摄路径 `0x79cd18` 调用 `0x7958c0`；其中 `0x795ab4` 读取 OrientationGroup 的 roll/pitch，`0x795ab8` 交换两路，`0x795abc` 保存 pitch 到 CaptureManager `+0x2294`。 |
| 原厂执行拍摄 | 同一正常路径稍后的 `0x79cd94` 调用完整拍摄计划 `0x79c3c8`。姿态保存发生在这个调用之前；没有证明它与实际曝光间隔固定或为零。 |
| 原厂附加元数据 | 拍摄计划返回后，`0x79ce78` 把 manager `+0x2278` 起的 `0x24e8` bytes 复制到本张 metadata payload；pitch 对应 payload `+0x1c`。 |
| 扩展冻结本张配置 | 原厂 RAW 入队调用点 `0x79d300` 的扩展入口核对 pool、node、RAW、metadata、payload、照片编号、Black Ref 分类。读取该 payload 的 pitch，并核对 manager 副本，连同开关和焦距只冻结一次。 |
| 卡与联机 | `jpeg_only_retire_75/receipt.cpp` 将同一份冻结结构传给卡收据及 `tether_jpeg_97/router.cpp`，共享照片状态 token。处理和重试不重新获取当前 LV 倾角或当前焦距。 |
| 横竖方向 | 原厂目录准备完成后才冻结本张旋转方向；入队时不读取尚未初始化的 pooled node 方向。方向变化／身份不符拒绝沿用，不能拿下一张照片参数替代。 |

原厂姿态组提供的是已经计算好的值。当前没有它的独立时间戳或硬件曝光同步证明；长曝光、等待外部机械快门期间若改变后背角度，不能声称所用角度等于曝光结束角度，也不能凭这次静态核查排除姿态传感器自身延迟。

## “拍摄俯仰”显示什么

菜单中的 **拍摄俯仰 / Capture Pitch** 是“上张 JPEG”对应任务的冻结俯仰，显示精度为 0.1°，实际校正使用冻结的原 float。

它与 LV 辅助框的实时倾角分开保存。新照片还在排队、尚未开始 JPEG 工作时，界面仍可能显示上一张 JPEG；开始处理新照片后更新。单次更改配置、移动后背、重试，均不会把同一照片的冻结值改掉。

每张普通 JPEG 的 token 单调递增。晚到的旧卡任务／联机结果不能覆盖已经开始的新照片结果；同张照片另一目标开始时也不能重置角度或把已完成状态退回“正在处理”。这避免多目标、异步顺序造成角度与保存结果串台。它不把 IQP 队列 ACK 宣称为 Capture One 已经保存文件。

## 验证

`check_capture.py` 检查原厂 12 条精确指令，编译并执行已有三组生产主机用例：

- `jpeg_receipt_retry`：实际收据分类、冻结值、晚目录方向、回放重试、回收身份、失败保 RAW、Black Ref 拒绝、卡和联机共享快照。
- `perspective_photo_status`：多照片／多目的地乱序，旧任务不能覆盖新任务，同张角度不可变，并发 token 与状态一致。
- `tether_jpeg_router`：实际联机分派及校正快照、失败与普通 RAW 回退。

另外复用 `verify_capture_metadata.py`，用 Unicorn 执行 User 中原厂角度 lane swap 和 metadata copy 指令，明确把真实传感器输入、元数据 wrapper 返回和 libc memcpy 作为主机边界；改变后续 live 角度后，本张副本仍不变。主机用例与指令模拟不等于本版实机姿态精度或画质验收。

```sh
build/native-audit-env/bin/python analysis/firmware/perspective_capture_119/check_capture.py \
  --user build/repro7.1.23/linked/P1Linux_RatioMask_JPEG_7.01.23.bin
```

默认记录见 `EVIDENCE.json` 与 `EVIDENCE_NATIVE.json`。若对新打包 User 复核，用 `--user` 指向本次构建，并使用 `--out` 写入该版本验证目录，避免覆盖旧产物证据。仅运行静态或主机测试时，不把失败／缺失的原厂指令模拟计为通过。
