# Delay Capture／延迟拍摄

面向 **7.1.15测试版**。页面中央显示时长，左右箭头调整，下方同页提供 **Apply／应用**。7.1.14用户确认原厂Dual EXP和帧平均的延迟本身已生效，但按钮未显示倒计时；本版修正显示与刷新，仍需机内验证。

## 设置方法

从原有的 **LV属性中的Delay Capture入口**，或 **相机／技术相机设置中的Delay Capture入口**进入；两处使用相同编辑方式及同一原厂参数。主拍摄页的快捷图标短按、长按也打开同一编辑器。没有新增另一套延迟设置。

1. 页面打开时读取当前时长。用左右箭头调整，范围为 **关（0秒）至30秒**。
2. 短按增减1秒，长按连续按1秒步进；到0或30停止，不循环。
3. 点击同页 **Apply／应用**才改变拍摄设置。直接返回或关闭页面不会应用草稿；再次进入会重新读取实际设置。

应用成功只表示原厂设置已写入并通过内存读回。重启保存及真实倒计时仍需实机确认。若显示不可用或应用失败，不把草稿当作实际值；失败后重新读取的值可能已经改变，因为原厂通知可以在设置写入之后失败。

## 倒计时与取消

- 开启后的快捷图标保持可见，0秒显示关闭图标；短按不会清零。
- Dual Exposure和Frame Averaging读取同一次原厂延迟的剩余秒数。帧平均在等待首帧、开始按钮仍可见时也显示；不会再增加一次延迟。
- 2–30秒倒计时尚未结束时，再短按当前快门／开始按钮请求取消。帧平均的Stop／Abort会联动取消尚未提交的首帧，并让原厂流程恢复拍摄设置。
- 到期已经提交的曝光不能通过取消延迟撤回。取消后可以重新开始。

## 使用范围

这是原有 **TechCam Delay Capture** 参数的编辑器。**XShutter的独立1–60秒延迟设置保持原版**，两者不是同一参数。选择30秒不代表延长XShutter的范围，也不改变第三方机械快门的同步方式。

倒计时、准备、曝光、读取与所需Black Ref继续使用原厂流程。它与 **Standby Mode／待命模式**独立；新时长不会自动放宽Always On原有的准入条件。触发、取消、组合模式及正常关机仍需分别测试。

## 返回旧固件之前

先在本版编辑器中将延迟设为 **关、1、2、3、4或8秒**并点击应用，再按既有流程回装。旧固件的列表不包含5–7秒或9–30秒，不要把新值留给旧列表解释。退出编辑页本身不会自动转换值。

## English quick guide

Open either original **Delay Capture** entry in LV properties or Camera/TechCam settings. Both edit the same native setting. The new page has a centered value, left/right arrows and **Apply** on the same page.

- Range: **Off (0) to 30 seconds**, one-second steps. Holding repeats; endpoints do not wrap.
- Arrows edit a draft. **Apply** writes it; Back/Close without Apply does not. Reopening reads the current setting.
- Applied means native setter plus matching RAM readback, not proof of persistent storage. Device timing and restart behavior remain unverified.
- The capture-screen shortcut stays visible for custom nonzero values. Both short and long press open the editor without clearing the setting.
- Native Dual Exposure and Frame Averaging display the same existing countdown on their visible shutter/Start control. During a 2–30-second pre-exposure delay, press it again to request cancellation. An already committed exposure is not undone. Current-version device display and cancellation remain to be verified.
- The separate **XShutter 1–60-second delay** is unchanged. Existing capture preparation, RAW and Black Ref flows remain native.
- Before downgrading to the old preset-list firmware, Apply **Off, 1, 2, 3, 4 or 8 seconds**.

[7.1.15说明](../RELEASE_7.1.15.md) · [模块与原厂接口](../../tools/firmware/delay_capture_98/README.md)
