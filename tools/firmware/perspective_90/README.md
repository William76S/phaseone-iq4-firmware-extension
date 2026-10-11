# Perspective Correction / 透视校正（测试）

7.0.23把此前仅显示辅助框的功能接入拍摄后的普通JPEG。**只校正俯仰，不校正滚转。** 原厂RAW及其元数据、Black Ref、录像、已有文件均不由此功能改写。LV仍显示原图加辅助框，没有实时像素拉正。

## 操作与范围

LV左侧白平衡吸管、Auto所在抽屉的建筑图标：短按开关，蓝点表示开启；长按打开“透视校正 / Perspective Correction”，设置“镜头焦距 / Lens Focal Length”（包含105mm）。存储格式需含JPEG，可选4K或24MP。拍完后自动校正、编码并按原存储策略保存；“上张JPEG / Last JPEG”显示处理或保存结果。

- 首版限定150MP彩色源14204×10652、原厂旋转值0的正常横向照片；不支持竖拍、Sensor+、其他传感器或移轴镜头不归零的情况。
- 手动焦距范围20–250mm，菜单提供23档。使用名义53.4×40.0mm针孔模型，不做镜头畸变校准。俯仰有效范围±35°，近奇点投影仍拒绝。
- 保持JPEG宽高，用同纵横比内接区域裁切再重采样，边缘视野会减少。精确零俯仰直接使用原RGB，不增加裁切或副本。
- 开关、焦距、状态仅本次开机有效；重启默认关闭、焦距未设置。关闭后后续拍摄回到原JPEG处理。
- Ratio Mask优先限制LV辅助线显示区域；遮罩不决定JPEG裁切。LV框是近似参考，不能作为镜头校准或像素级裁切承诺。
- 两张叠加的参考图和独立`DExxxxxx.JPG`仍使用原始已渲染RGB，避免两张不同投影先拉正再叠加；此次校正只用于普通单张JPEG。
- 历史/手动批量导出无本次拍摄收据，不使用当前相机倾角冒充旧照片的角度。

## 每张照片自己的俯仰角

精确原件为XFSystem8.02.0的P1Linux6.03.21 User，11874544字节，SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`。

| 原厂地址 | 验证的行为 |
| --- | --- |
| `0x7958c0` | CaptureManager原厂元数据准备函数，保存manager于x19，并建立x20=manager+0x8000。 |
| `0x795aac`–`0x795abc` | 从manager+0x8100取得OrientationGroup；读group+0x1a8的两个float，`rev64 v0.2s`把roll/pitch交换为pitch/roll，存于manager+0x2294/+0x2298。 |
| `0x79cd18` | 原厂拍摄路径调用上述元数据准备函数。 |
| `0x79ce68`–`0x79ce78` | 取得本张mono metadata wrapper+0x40的payload，从manager+0x2278复制0x24e8字节。因此payload+0x1c是本张pitch，+0x20是roll。 |
| `0x79d300` | 既有新RAW入队hook；普通照片身份已分类，且元数据已复制。没有新增拍摄控制hook。 |

`make_capture_pins.py`按精确原件生成4个窗口；完整构建核对最终User，拍摄收据首次读取角度前也核对。`jpeg_only_retire_75/receipt.cpp`把单次原子读取的开关/焦距与本张metadata pitch冻结到现有收据；同时比较manager快照。JPEG阶段通过serial、epoch、node、index和RAW/metadata身份取回，Replay等待/重试不改变它。不会读取最后一次LV角度来代替拍摄角度。原厂传感器自身新鲜度、正负方向和精度仍需实机验收。

## 像素与资源生命周期

`capture_capacity_70/storage_runtime.cpp`的原厂RGB→JPEG编码边界新增可选处理。它只在普通新拍收据启用时读取冻结参数：

1. 验证收据、源尺寸、旋转、角度和焦距；RAW解码/校准/Black Ref不变。
2. 分配独立紧密RGB24输出，最大5660×4245×3=72080100字节；源RGB保持只读。
3. 使用`Rx(pitch)`透视投影及内接同纵横比区域，逐行建立映射，整数双线性采样；每16行复核当前写卡任务身份。
4. 原厂质量100编码器读取校正RGB；普通JPEG全部必需卡目标完成发布后才显示保存成功。
5. 同步调用结束或异常展开均释放输出副本；失败不发布半张图，沿既有失败清理结束pending，JPEG Only保留本张RAW。

无新线程、卡租约、长期像素缓存或持久配置。精确零俯仰和功能关闭都不分配校正RGB。耗时页的总计包含校正，但校正未单列，不可把总计减项简单当成原厂RAW处理耗时。实际额外内存峰值、速度和边缘画质未实机测量。

## LV入口与验证

既有`make_pins.py`的19个窗口绑定LV→level→OrientationGroup以及左侧原厂IconButton/布局。左侧VT `0xb86a10`的`+0xa0`拥有VT `0xb848f0`的IconControl，资源在后者`+0x80`；不能套用右侧按钮布局。新150×80按钮在全部原厂控件后追加，保留Auto曝光标尺动态出现。先原厂append，后新增，退出沿既有原生所有权清理。

正式主机检查：`python3 tests/run_current.py`。包含实际生产收据的延迟/重试身份、Black Ref拒绝；实际JPEG worker的成功、零角度、内存/身份/方向/编码/写卡失败；合成倾斜平面拉正、源不变、输出边界、取消与完整24MP缓冲；左右菜单、中文、蓝点及滚转不影响辅助框。

`verify_capture_metadata.py`用可选Unicorn执行最终User中的原厂角度交换、元数据复制参数和memcpy包装器；硬件读数、metadata wrapper返回及libc memcpy是显式主机边界。`emulate_left_shortcut.py`继续执行原厂构造前缀和最终入口包装器。主机验证不是实机方向、JPEG画质或启动恢复验收。

## 禁用与恢复

短按关闭建筑图标或正常重启。已有校正JPEG不自动还原，建议首测IIQ+JPEG以保留源。应用可正常启动时，按原厂卡载流程回装保留的7.0.22即可回到仅辅助框；无新配置格式需要迁移。不能把正常菜单回装当作启动失败时已有独立恢复。
