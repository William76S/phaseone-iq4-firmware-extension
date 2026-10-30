# IQ4 7.6 · 整机应用性能优化

2026-10-24。包版本 **7.6.0**，P1Linux/IQ **7.06.0**，System **9.06.0**。这是应用层更新，延续7.5.20的功能与设置，不增加菜单，也不改变工作频率上限。

**2026-10-25后续审查：** 下述联机复用优化在生产零mask快照下未生效；录像空闲等待还会影响模式准备推进。两项已在[7.6.1](RELEASE7.6.1.md)修复；本7.6包本身保持不变，见[审查记录](reviews/2026-10-25-7.6.md)。

## 改了什么

- **JPEG图库减少读卡。** 查询尺寸、方向时只读取JPEG头部和实际文件尾标记；不再为这些信息读入整张图。普通JPEG Only与两张叠加合成图的回放准备，共用一份本次读入的压缩文件。保留原有缩略图／预览各自的完整解码与采样方式，放大回放的横坐标每行重复计算改为每次解码计算一次。
- **减少联机重复渲染。** IQP联机任务正在等待同张卡上JPEG处理时，可以接收其编码结果的私有副本。严格匹配照片身份、尺寸、裁切、透视参数、LUT、光晕和颗粒种子；内存不足或匹配不上时沿用独立渲染。两个目的地仍分别确认保存／传输，不把卡保存当成电脑收片成功。
- **减少取景计算。** 叠加参考图的横向映射每帧计算一次；LUT用SIMD并行计算RGB三通道，插值、取整与强度定义保持。
- **停止功能后减少空唤醒。** 音乐与录像工作线程在真正空闲时等待命令，不再分别每20／100毫秒醒来检查。重新开始、停止与关机有明确唤醒；录像正在准备、录制和清理时保留原有定时检查。

## 已验证的结果

| 检查 | 结果 | 能说明什么 |
| --- | --- | --- |
| 15,312,533字节真实JPEG元数据探测 | 读取4,098字节 | 读取请求减少；不是相机耗时测量 |
| 入库＋元数据/预览回放脚本 | 打开5→3次，read调用1170→470次 | 同一文件与图像结果；缩略图／预览像素哈希一致 |
| LUT完整RGB8颜色空间，五档强度 | 每档16,777,216种颜色，0字节差异 | 所测非线性33阶表、非默认DOMAIN与越界表值下保留原输出 |
| LUT主机耗时 | LCD 3.92→3.54ms；4K 113.15→102.68ms；24MP 249.37→223.48ms | 同一Mac、同一编译参数的纯算法比较；不能换算为IQ4速度 |
| 新旧JPEG解码比较 | 缩略图、fit、crop、方向、行尾填充一致；截断熵流仍拒绝 | 没有用头部探测代替完整JPEG解码 |
| 保存与线程测试 | 单SD／镜像卡／取消／发布失败、晚到副本／参数不符／重复消费、待机后重新开始与关机通过 | 主机模拟与真实文件测试，设备验收独立进行 |

精确构建、回归数量和安装物身份见[验证记录](verification_7.6.0/README.md)。实现及可复核数据见[性能修复记录](../analysis/firmware/system_performance_146/fix_7_6/README.md)。

## 保留的保护与边界

JPEG Only删除临时RAW前仍完整解码JPEG，并要求全部必需卡输出关闭、发布成功和准确RAW身份。Black Ref、RAW位深、压缩、校准、长曝光、原厂Dual EXP／帧平均及动态调频租约没有修改。固件仅替换User，内核、传感器与FPGA时序保持原样。

联机复用是有机会时交接给**已在等待的同张IQP任务**，没有常驻JPEG缓存，不保证每张都命中。卡先完成而IQP尚未开始、无卡、身份不符及分配失败时仍独立渲染。原厂渲染本身、双RGB工作区和发布等待尚未优化；没有提高电压、超频或减弱保存检查。

本版未刷写相机，不能承诺整张JPEG耗时、整机帧率、温度或续航的实际提升。安装方式沿用既有FWP流程。建议先确认4K／24MP、JPEG Only重启回放、R+J联机、开关录像后再次录制，并保留一张长曝光或FA的验证。

## English

7.6.0 reduces JPEG metadata I/O and shares one immutable compressed input during replay preparation. It hoists display/decode coordinate work, computes LUT RGB lanes with SIMD using the same arithmetic, and blocks idle melody/video workers on explicit command generations. A waiting IQP job may reuse a private copy of the same card JPEG when its full capture snapshot matches; storage receipts remain independent. OOM/mismatch retains the existing render path. RAW, Black Ref, exposure timing, FPGA and power-policy protections remain unchanged. Host comparisons and source builds are verified separately from camera acceptance, which is pending.
