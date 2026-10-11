# IQ4 7.0.21：左侧透视开关修复

2026-10-12 · P1Linux/IQ **7.00.21** · System **9.00.21**。

7.0.20的透视辅助入口仍不出现，因为左侧原厂IconButton被错误地按右侧菜单按钮校验。本版分别识别两种控件，并从左侧按钮拥有的IconControl取得正确资源。保留严格版本、类型及原指令检查。

进入Live View左侧WB吸管/Auto抽屉，建筑图标位于原厂按钮之后；Auto开启曝光标尺时，建筑图标排在标尺之后。短按蓝点开关，长按进入中英双语透视辅助菜单设置焦距。原厂按钮尺寸保持，新按钮150×80，继续使用原厂可见项布局。

透视辅助仍为测试功能：只在150MP、正常横向、未放大、零移轴模型下画青色预测裁切框；优先尊重Ratio Mask。不改变保存的图像；重启关闭并清空焦距。

[下载与安装](../deploy/iq4_7.0.21/README.md) · [验证证据](verification_7.0.21/README.md)

原厂构造代码和实际新旧固件包装器的主机模拟已复现旧版拒绝、新版追加；33组正式回归、57工具测试、两次逐对象一致构建通过。**本版未在相机上验证显示和触摸**，不能以模拟替代实机。

## English

The left LV Perspective Guide control was rejected because the adapter expected the right-side menu button type. This build checks the actual IconButton type and obtains resources through its owned IconControl. Native WB, Auto, exposure scale and existing right-side controls remain.

Tap the building icon to toggle the blue indicator; hold to set focal length. The preview does not correct saved photos. Native-prefix and linked-wrapper emulation reproduce the old rejection and new insertion; physical display and input validation remain pending.
