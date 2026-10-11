# 8K JPEG 请求与渲染矩形：坐标顺序及边界取整

本页是独立静态复核，针对 7.0.4 用户报告的「8K 渲染请求不匹配」。
该状态由多个检查共用，单凭文案不能断言相机已进入像素渲染。
本页说明已找到的请求坐标 ABI 错误，以及下一层 Settings 检查应该保留的条件。
不构成 8K 实机成功、边界无接缝或吞吐验收。

所有地址绑定原厂 ELF `analysis/firmware/extracted/P1Linux_6.03.21.bin`：

```text
SHA-256 9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb
```

地址为 ELF 虚拟地址。有限指令证据入口为
[native_reviewer/native_disassembly.txt](native_reviewer/native_disassembly.txt)，
复核方法见 [native_reviewer/README.md](native_reviewer/README.md) 与
[verify_native.py](native_reviewer/verify_native.py)。该有限文件只包含登记的
ABI 窗口，不声称涵盖本页追踪的所有下游指令；其余地址须从上述精确原件
按需反汇编核对。`build/` 中的临时完整反汇编不是文档或公开分发入口。

## Request 与 Settings 使用不同的坐标顺序

| 对象 | 字段顺序 | 精确位置 |
| --- | --- | --- |
| 原厂入队 Request 的矩形 | `X, Y, width, height` | `+0x10/+0x14/+0x18/+0x1c` |
| RenderEngine Settings 的普通矩形 | `Y, X, width, height` | `+0x10/+0x14/+0x18/+0x1c` |
| Settings 的 derived ROI | `Y, X, width, height` | `+0x2b8/+0x2bc/+0x2c0/+0x2c4` |

不能因为偏移数字相同而把这三种矩形当成同一种 ABI。

原 Request 中的矩形对象从 `+0x8` 开始，首项为 vtable。矩形构造器
`0x457cf0..0x457d44` 将四个参数分别存到对象 `+0x8/+0xc/+0x10/+0x14`。
原厂右下角 getter `0x464658..0x464690` 用第一坐标加 width 减 1、
第二坐标加 height 减 1，确认第一项是 X、第二项是 Y。

consumer 则有明确的交换：

```text
0x7b7b58  request+0x14 -> sp+0x618  (Y)
0x7b7b60  request+0x10 -> sp+0x614  (X)
0x7b7dc0  w5 = sp+0x618
0x7b7dc4  w2 = sp+0x614
0x7b7df0  w1 = w5
0x7b7df4  48d864(rect, w1, w2, paddedWidth, paddedHeight)
0x7b7dfc..0x7b7e04  复制 rect 到 Settings+0x10
```

`0x48d884/0x48d890/0x48d89c/0x48d8a8` 依次存 w1/w2/w3/w4，
所以此处得到 `Y,X,width,height`。
`0x9824c0` 将 width 加到第二坐标，`0x9824c4` 将 height 加到第一坐标，
再次确认 Settings 使用 Y,X。

旧扩展把 private Request 写成 Y,X，但按 Settings 的 Y,X 去校验输出；
原 consumer 会再交换一次，非对角 ROI 就无法符合预期。
修正应在 Request 的写入／身份检查处使用 X,Y；像素 hook 对 Settings 的
Y,X 读取无需反转。主机 consumer 替身也必须模拟这次原厂交换。

## scale=1 时，+5 是原厂请求邻域，不是内部像素 padding

在 `request+0x71=0`、`request+0x24=0` 的路径中，consumer 不进入
旋转后的 leading-border 原点调整。
`0x7b7b48..0x7b7b54` 把两个原始 border 都设为 6；
`0x7b7d48..0x7b7d84` 计算：

```text
extraWidth  = 6 * trunc(1 / scale) - 1
extraHeight = 6 * trunc(1 / scale) - 1
```

scale=1 得到 extra=5，因此普通 Settings 矩形为
`{Y, X, tileWidth+5, tileHeight+5}`。
这与 `CImageBuffer` 自己的两侧 padding 是不同的层次；读取实际像素仍须
使用 region getter，不能把 BASE 指针视为第一有效像素。

## 零角矩阵、半像素与 derived ROI

Settings 构造器 `0x7bbc54` 在 `+0x1c8` 构造尾部对象；
`0x7bbbb0` 将该对象的 `+0xc9`，即 Settings `+0x291`，置零。
因而原生 `0x963a7c..0x963a80` 会执行 `0x964240..0x96428c` 的
几何变换前缀，然后读取 derived ROI。扩展预先运行相同前缀，不需要把
`+0x291` 改为真或跳过原厂计算。

前缀依次调用 `0x984670`、`0x9846c0`、`0x9834e8`、`0x982498`，
并调用 `0x983540`、`0x9846b8` 配对析构。
`0x9846c0` 从 Settings `+4/+8/+0xc` 读取有效宽高和角度：
矩阵 `+0x38=1`、`+0x40=angle`、`+0x48/+0x50` 为宽高中心，
透视、翻转和额外裁切参数在这条构造路径中归零。

零角路径 `0x985ca8` 的计算得到单位射影矩阵，以及负的图像中心补偿。
`0x987848` 的 mode=2 分支在 `0x9876dc..0x9876ec` 调用 `0x9863e8`，
随后进入 `0x9862f0`：前者应用射影及中心补偿，后者加回图像中心。
对该零角、单位矩阵路径，两者净效果是保持原坐标，不是移到另一图像中心。
这一结论仅针对扩展指定的零角请求，不推广为任意原厂旋转／透视参数。

`0x9824d8..0x9824f0` 对矩形起点与终点加 0.5；
`0x982564..0x9825c4` 做反射边界保护和全图裁切；
`0x9825c8..0x9825d8` 对结束位置向上取整、起点向下取整。
用 X 方向说明，Y 方向完全对应。设源有效宽度为 W：

```text
start = X + 0.5
end   = X + tileWidth + 5 + 0.5
derivedX   = floor(max(0, min(2*W - end, start)))
derivedEnd = ceil(min(W, max(-start, end)))
derivedWidth = derivedEnd - derivedX
```

上述算式按 AArch64 指令语义解释：FMSUB 是 `addend - product`，
FNMSUB 是 `product - addend`；不能按名称猜测相反的符号。

对有效的四象限请求，tile 的宽高均至少为 6：

- 普通内部块的 derived 起点仍为 X,Y；宽高通常是 tile+6。
- 最右／最下块超出的 +5 邻域被裁到 W,H，derived 宽高仍覆盖完整 tile。
- 贴边且仅宽／高 1..5 像素的任意小 ROI 可能因反射保护向内移动原点；
  不能用本页证明所有 ROI 原点恒等。本扩展的四象限不是这种请求。

以 14204×10652 和四个 7102×5326 ROI 为例，静态算式结果为：

| Request X,Y | Settings Y,X,W,H | derived Y,X,W,H |
| --- | --- | --- |
| 0,0 | 0,0,7107,5331 | 0,0,7108,5332 |
| 7102,0 | 0,7102,7107,5331 | 0,7102,7102,5332 |
| 0,5326 | 5326,0,7107,5331 | 5326,0,7108,5326 |
| 7102,5326 | 5326,7102,7107,5331 | 5326,7102,7102,5326 |

最后所需像素的坐标是 `X+tileWidth-1,Y+tileHeight-1`。
这些结果都覆盖该像素，因此无需为右边／底边丢弃 derived 起点检查。
该覆盖结论不等于实际 demosaic、镜头校正、采样相位或拼接接缝已经验收。

## 修复与验证边界

应修正 Request 坐标写入、原请求身份读取及替身 consumer 的交换。
保留 Settings 普通矩形、derived 起点／范围、实际 view format／stride／
arena 范围、原厂返回值和完成生命周期检查。
原厂原请求的照片 ID 和 inclusive endpoint 还有独立的身份／矩形约定；
它们不能用本页的 Settings 顺序来代替。

本次只读复核及算式检查没有访问设备、修改固件或验证机内 8K 输出。
实际 7.0.4 状态拒绝仍是有效反馈；新候选还需设备验证。
