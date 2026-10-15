# Always On 快门显示修复：真实技术相机界面

7.1.14 的实机画面仍有快门／光圈图标和不断累加的秒数。此处记录 7.1.15 的离线原指令验证，不代替后背上的实机验收。

## 原因与改动

关闭电子快门时，主界面使用 `UiIQ4TechCamControl`（主 vtable `0xbac0a8`），不是旧判断中的 `UiIQ4CaptureButtonControl`（`0xbadbb0`）。170px 原厂快门按钮位于三个原厂布局对象内：`UIPanel → UIVBox → UIPanel → TechCam control`。原来的直接父控件判断拒绝了此路径。

普通拍摄控件的 `+0x280` 由构造参数 x7 绑定，实际是 `SequenceStartDelayMs`，不是 `TechCamTimeToCapture`。技术相机界面的真实倒计时与状态绑定在 `+0x1d0` / `+0x1d8`。另外，执行原厂 Bool DTO 构造后，`RemoteCapture+8` 的实际 secondary vtable 是 `0x9f1988`；`+0x20` 为 `0x9f19c8`。旧人工测试对象里错误的 `0x9f1920` 导致严格身份检查拒绝真实对象。

秒数在 `UiBoolButton` 内绘制，但时间旁的光圈图标是 `54aa0c` 创建并接到按钮 `+0xd8` 的独立 `UiImageControl`，随后由 UI 树单独绘制。仅跳过按钮的前景和文字仍会留下这个图标。因此保留原按钮圆圈，分别跳过两处状态叠加绘制：

| 原位置 | 原字节 | 隐藏时继续 | 正常时继续 |
| --- | --- | --- | --- |
| `0x54a2b0`（按钮） | `e22740f9` | `0x54a7a0` | 重放 `ldr x2,[sp,#0x48]`，到 `0x54a2b4` |
| `0x4addf0`（嵌套图标） | `e02740f9` | `0x4ae044` | 重放 `ldr x0,[sp,#0x48]`，到 `0x4addf4` |

第二处只接受原厂图像控件 vtable、其真实父按钮、父按钮 `+0xd8` 的互相引用及上述严格控件／DTO 来源。`4addf0` 前的背景临时对象已在 `4addec` 清理，隐藏分支使用已有的矩形返回路径；没有跳过待析构的图像临时对象。

显示仅在有效 Always On 与原厂状态 0/1/2 时隐藏。Original、LV 暂停、Black Ref 状态3、未知状态，以及同一 RemoteCapture 的真实延迟拍摄票据，都沿原厂路径显示。只读查询有效票据，不以菜单配置值或旧 UI 标志判断。控制对象、DTO、计时器和捕捉流程均不写入。

## 验证

`check_native.py` 执行原厂 UInt／Bool／StateTime DTO 构造、技术相机源字段绑定窗口、三层布局构造和真实 attach、快门按钮构造及两个原厂 draw 函数，并接入新编译的生产谓词／汇编桥接。服务替身主动破坏 caller-saved 通用／向量寄存器；四个桥接用例确认 X0–X30、Q0–Q31、SP、NZCV 均保存，仅正常分支重放的原指令改变其目标寄存器。

七个绘制用例均通过。实际 7.1.14 User 继续绘制圆圈1305、前景1304、嵌套光圈1376和3s；候选有效 Always On 只绘制圆圈1305，没有文字。Black Ref、Original、真实 Delay、未知状态与错误父布局都保留原厂图标和文字。按钮／嵌套图标存储及返回矩形保持。严格 host 用例也通过，涵盖损坏身份、错误来源、读取失败、异常、有效模式中途暂停和新 pin 逐窗破坏。

所有原厂窗口、生产读源条件的原字节见 `SOURCE_CONTRACT.json`；本轮额外图像窗口见 `ADDED_IMAGE_CONTRACT.json`。绘制结果及对象哈希见 `NATIVE_EXECUTION.json`。

复跑：

```sh
build/native-audit-env/bin/python analysis/firmware/standby_draw_108/check_native.py --previous-user build/repro7.1.14/linked/P1Linux_RatioMask_JPEG_7.01.14.bin
```

## 边界

3s 与光圈1376是明确提供给原厂 UI 绑定方法的显示输入。完整 TechCam 状态／计时器通知排程没有验收；尝试完整事件调度的未通过检查单独保留为未完成，不纳入通过结果。有效模式、延迟票据、自读、全局对象登记、系统锁／条件、计时调度、分配器、字体／图像／画布服务均为明确替身。没有设备访问、实际像素比较、完整应用启动或 RAW/Black Ref 实际拍摄结果。实机仍需确认 7.1.15。
