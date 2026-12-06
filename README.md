<p align="center">
  <img src="assets/readme/overview.png" width="1200" alt="IQ4 · JPEG · Color · Live View" />
</p>

# Phase One IQ4 功能扩展

为 Phase One IQ4 增加机内 JPEG、色彩 LUT、胶片效果、构图工具和录像等功能。

刷机有风险, 固件仅供学习参考, 请自行研究、判断。

当前版本 **7.6.7**，机内版本为 **IQ 7.06.7 / System 9.06.7**。

[下载固件](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.7/IQ4_7.6.7.fwp) · [完整包与许可](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.7/IQ4_7.6.7_bundle.zip) · [更新日志](CHANGELOG.md) · [English](README.en.md)

## 防闪烁状态

![50Hz / 60Hz 显示示意](assets/readme/antiflicker.png)

蓝色表示 XF 机械快门，黄色表示电子快门；频率显示在 SD 图标后，只显示当前选定的 50Hz 或 60Hz。上图为显示示意。

## 功能

![JPEG 输出](assets/readme/features-jpeg.zh.png)

![色彩与胶片](assets/readme/features-color.zh.png)

![取景与白平衡](assets/readme/features-framing.zh.png)

![拍摄控制](assets/readme/features-capture.zh.png)

![联机与录像](assets/readme/features-tether.zh.png)

![系统功能](assets/readme/features-system.zh.png)

## 安装

将 `.fwp` 文件放到 SD 或 XQD 卡根目录，通过相机原厂固件更新菜单安装。完成后核对 **IQ 7.06.7 / System 9.06.7**。

扩展基于 **XFSystem 8.02.0 / P1Linux 6.03.21**，仅替换 IQ4 的 User 应用。安装到 8.03.3 系统时，其 User 应用同样会被本扩展版本替换。

## 本版更新

7.6.7 修复首次登记照片时遇到锁竞争，可能只保存 RAW 而没有安排 JPEG 的问题；覆盖单 SD、单 XQD 和双卡，保留每张照片拍摄时的输出参数与效果。

保留 7.6.6 的 JPEG 重试和单 SD 唤醒修复。本版为测试版，已通过主机回归，尚未完成相机及实际 SD 卡验收。详情见[版本说明](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/tag/v7.6.7)。

## 源码

扩展源码位于 [src](src/)，构建与开发工具位于 [tools](tools/)。

## 许可

第三方许可随完整包提供，详见[组件说明](licenses/THIRD_PARTY_NOTICES.md)与[光晕模块许可](licenses/HALATION_NOTICE.md)
。

This software is based in part on the work of the Independent JPEG Group.
