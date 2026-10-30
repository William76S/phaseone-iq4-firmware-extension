# 胶片颗粒接入证据

7.5.19复用7.5.18已核对的RGB8编码入口，不新增原厂指令hook。
普通卡与联机路径在LUT、Halation之后调用`Iq4GrainPixels143::prepare`；
两张叠加只在最终混合之后调用。参数在正向普通照片分类后、原厂入队之前冻结。

已知输入为交错RGB8、紧凑宽度×3行距，核心额外支持显式stride。
精确原厂色彩空间／传递函数仍未完整标定，本算法直接对显示RGB码值施加单色扰动，
不假定取得线性RAW。没有修改颜色空间转换、JPEG质量100或原厂编码器。

原厂依据沿用[光晕接入记录](../halation_142/README.md)：

- 普通照片入队连接点`0x79d300`，`receipt.cpp`冻结策略后再委托原厂。
- 编码连接点`0x8e1610`／`0x8e1b78`，调用原厂编码器`0x98d8a8`。
- 原厂编码器输入3通道RGB，行距参数为自动width×3；本版只改变私有输入像素。
- 存储菜单原入口`0x4f052c`，父标题389；原厂标题分派扩展上限同步至1286。
- 配对回放保护来自`double_exposure_gallery_78/gallery.cpp`：提交JPEG-only替换必须确认
  RAW卡存在位均已清除；冷补扫发现同名IIQ节点即跳过JPEG独立入库。

`REVIEW.json`记录源文件、原件窗口、对象差异、测试及结果身份。
`RESULTS.json`保存合成/实景的像素检查、主机耗时、实际JPEG大小和照片来源。
`TARGET.json`来自最终User字节的ARM64模拟：6组像素与15个标题ID。
`SOURCE.json`绑定本次实现及检查源；`ADDITIONAL_HOST_CHECKS.json`记录开启效果时
的RAW/黑参考分类检查、消毒器与工具检查。所有结果均为离线；相机未访问。

## 复现

1. 根据根目录BUILD.md准备固定版本输入，运行`python3 tests/run_current.py`。
2. 运行`python3 tools/firmware/film_grain_143/validate.py`。实景使用既有
   `build/halation142/fixtures`中3张公开照片；每个输入先核对既有来源记录的SHA256。
   缺少时先按光晕模块说明获取公开测试素材，不使用私人照片。
3. 完整源码构建后，在已安装Unicorn的主机环境执行：
   `python3 analysis/firmware/film_grain_143/target_check.py --build build/repro7.5.19`。
   部分macOS沙箱限制JIT，需要允许模拟器在主机运行；不需要设备会话。

装机后建议先用“细／弱”拍R+J一张和JPEG Only一张：前者机内仍显示RAW，读卡的JPG
有颗粒；后者直接显示JPEG。再按实际使用检查24MP、正常重启恢复和LUT／光晕叠加。
这些步骤尚未执行，不能将本目录证据当成硬件验收。
