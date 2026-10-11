# 手动色温与色调：接入研究

2026-10-12。此页记录新增功能的接入依据，**不属于 7.0.10 已实现功能**；没有新增菜单、安装包或设备验收。

## 原厂功能与新增目标

[IQ4 官方手册](https://www.phaseone.com/wp-content/uploads/2022/01/XF_Manual_Book_IQ4_2022_Interactive.pdf) 的 Custom White Balance 章节说明：在 LV 或已拍照片上用吸管取样，保存到 Custom 1/2/3，随后拍摄采用该设置。原厂已有自动、预设和三个自定义槽；本次希望增加的是不依赖参考照片取样的数值设置入口。

拟在原厂白平衡界面增加手动色温（K）与色调（绿／洋红轴），复用现有自定义白平衡后端。输入、加减和长按步进应共用一份设置。可用范围、色调单位和取整必须依据原厂转换函数确定，尚未承诺具体范围或与其他品牌相同的数值。

## 已找到的依据

原厂 User 输入固定为 P1Linux 6.03.21，SHA-256：

`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`

静态研究找到 Kelvin/tint 双向转换、按传感器选择的色温表，以及 WbCustomHandler 与 Custom 1/2/3 的 RGB 参数读写。具体原指令、参数与未闭合事项见 [原厂白平衡研究](../../analysis/firmware/manual_white_balance/README.md)。它们支持复用原厂白平衡的路线，不能证明新界面已生效。

[官方 ImageSDK 示例](https://developer.phaseone.com/sdk/docs/11_sample_applications/ImageSdk_samples/1_color_manipulation.html) 也区分 RGB 白平衡增益与用户看到的 temperature/tint，转换需要查表。因此不能把一个通用“色温转 RGB”公式当成 IQ4 的原厂白平衡，更不能把主机 ImageSDK setter 当成机内相机 setter。

## 接入与验收边界

- 设置应沿原厂通知和保存机制激活对应自定义槽。修改前保留该槽的旧值，保存失败不显示成功；不能直接覆写整个系统配置或传感器校准表。
- 目标是 LV、后续拍摄 JPEG 及 RAW 的拍摄白平衡记录一致。RAW 像素、位深、Black Ref、校准、压缩与热保护继续使用原厂流程。不能在 RGB 输出后叠一层颜色来冒充白平衡设置。
- 已保存 JPEG 的像素不会因改拍摄白平衡而重新生成；历史 RAW 的单张后期调整是另一项功能，不在本入口中隐式修改。
- 需验证自动／预设／手动互切、三个槽、冷启动保存、LV 开关与放大、4K/24MP JPEG、IIQ 的 Capture One 拍摄白平衡读回，以及叠加／录像／原厂 Dual EXP/Black Ref 的兼容性。
- 传感器色温表缺失、Achromatic、转换失败、超出有效范围或后端身份未知时，不提供无效数值控制，不以猜测增益写入相机。

当前仅静态分析；还没有主机执行原厂白平衡算法、临时实机或持久验收。
