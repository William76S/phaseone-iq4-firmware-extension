# IQ4 halation 接入与验证证据

本轮承接7.5.17现有JPEG／LUT链，iPhone模式调查未变成产品功能。
本目录记录静态和主机结果；没有连接、刷写或控制相机。

## 接口事实与边界

| 项目 | 已证实 | 假定／未验证 |
| --- | --- | --- |
| 图像阶段 | 普通4K/24MP原厂显影之后，透视／裁切／LUT之后，JPEG编码之前 | 原厂完整色调曲线、ICC与精确传递函数未还原 |
| 像素 | 紧凑交错RGB8，R/G/B三字节，stride=width×3；24MP现有packer从RGBA字节1/2/3取RGB | 不是线性16bit，不是YCbCr422；不套用GR地址/描述符 |
| 尺寸 | 普通3840长边4K、150MP输入的新拍5660×4245（方向可交换），之后可按设置裁切 | 历史IIQ及其它原厂源格式仍受既有准入约束 |
| 缓冲所有者 | 原厂消费者完整退出后才用已有私有packed输出；卡来源借用时只读；裁切／LUT副本可原位处理 | 没有借“应用成功返回”替代原厂异步consumer fence |
| CPU／并发 | AArch64 Linux用户态、同步JPEG worker；现有卡和IQP分别管理作业；沿用DVFS租约 | 此次没接DSP、GPU或新的FPGA计算接口，也未测设备热负载 |
| 内存 | 有界uint16能量图、短行缓存和私有输出；先分配后写，失败保留原图 | 没测当前设备实际剩余heap，不挤占或改写原厂RAW arena配置 |
| 缓存 | 仅CPU私有内存，编码同步读取；现有原厂读写租约保持 | 未新增DMA消费者，不需要照搬GR的cache地址 |
| 参数 | RAW正向普通拍摄入队时读一个原子word，卡/IQP/第二张合成各用冻结副本；保留LUTgeneration | 原厂Style自身的完整曝光时序没有重新验证；灰轴取sRGB假定 |
| 回放 | 独立JPG的小缩略、屏幕预览和放大由保存的JPG解码，沿相同文件身份／目录代次关联 | 初始原厂RAW预览、IIQ+JPEG成组RAW预览不染色；没有声称所有RAW预览匹配JPEG |

入口原件固定为P1Linux6.03.21，SHA256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。

- `0x79d300`既有`iq4_new_raw_enqueue_thunk_55`：普通拍摄分类后冻结参数；Black Ref不获得该普通JPEG效果收据。
- `0x8e1610`／`0x8e1b78`既有`iq4_stock_jpeg_encode_write_01`：原目标`0x8e1d70`，x0任务、x1文件名、x2 RGB、x3宽、x4高。
- 原厂编码器虚表`0xdce100`、`+0x20 → 0x98d8a8`：x0编码器、x1 RGB、x2宽、x3高、x4质量100、x5输出、x6容量；返回编码长度。
- IQP复用`PixelTransform::run`，其生命周期覆盖`iq4_tether_jpeg_render_97`同步渲染／编码；不增加协议hook。
- UI复用Storage Setup的既有`0x4f052c`连接与原厂SubMenu／MenuItem构造；该父菜单title389，不是System Settings。
- 独立JPG预览／缩略入口见`double_exposure_gallery_78/gallery.cpp::thumbnail/preview_cache78/decode_image`。

既有原指令窗口、调用和异常展开继续由完整构建检查。新增对象211，仅用既有JPEG回调，没有增加原厂分支hook。

## 本目录结果

- `RESULTS.json`：原始C/TS逐字节比较、合成／真实照片、四个RGB变体、M2 Ultra计时和内存。
- `TARGET.json`：从**实际链接后的User**读取ARM64光晕函数，六个场景与主机逐字节一致，另验证12个实际标题分发编号。malloc/free/memcpy/memset为有界替身。
- `SOURCE.json`：本轮源码、表、工具和输入的哈希；与固件预处理闭包并非同一种证明。
- `PHOTO_SOURCES.json`：原照片出处、许可、哈希。原图及渲染比较只保存在忽略的build目录，不混入源码资产。
- `REVIEW.json`：尺寸／padding、取消、所有权、默认Off、参数竞争和原厂RAW边界的检查结果。

主机比较页是`build/halation142/comparison.html`，含同一区域放大；真实照片只是可用测试素材，**不是IQ4设备采集验收**。
详细参数、收益、成本和复现方式见[模块说明](../../../tools/firmware/halation_142/README.md)。
