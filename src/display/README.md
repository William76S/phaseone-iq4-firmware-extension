# 显示与 Dual EXP

本版的机内显示模块包括比例遮罩、随遮罩适配的构图辅助线，以及原厂 Dual EXP 的曝光差调节。完整固件从项目根目录按 `BUILD.md` 构建；实际编译入口由 `tools/repro/recipes.json` 列出。

## 比例遮罩

LV 右侧的 Ratio Mask 图标短按开关，开启时显示原厂样式的蓝点；长按进入比例和透明度设置。比例为 XPan 65:24、16:9、3:2、1:1、横向 5:4、横向 7:6、21:9、17:6。关闭由图标控制，比例菜单不含 Off/Native。透明度为 0–100%，步进 5%；开关、上次比例和透明度分别保存。

遮罩根据完整取景范围与当前 LV 缩放、平移和裁切映射到屏幕，构图辅助线使用同一有效构图框。叠加预览先绘制、遮罩后绘制；遮罩只影响显示，不裁切 RAW/JPEG，也不烧入录制视频。无法核实的原厂显示映射继续使用原厂显示路径。

当前入口：

- `tools/firmware/ratio_landscape_78/display.c`：显示几何与辅助线框。
- `tools/firmware/localization_70/ratio_menu.c`：比例、透明度、状态和中文菜单。
- `tools/firmware/display_pin_compat_77/ratio_quick.cpp`：LV 图标、蓝点和长按事件。
- `src/runtime/ratio_mask_settings.c`：配置持久化。

## Dual EXP

`dual_exposure.cpp` 扩展原厂 Dual Exposure 页面：加减按钮调整 +1/3 EV 至 +5 EV，默认 +3 EV。曝光差写入原厂 Ratio 参数，快门计算继续调用原厂量化和范围接口；初始帧保留原厂快门／读出边界，长帧不再套用扩展的一秒上限，按曝光倍率及原厂量化和保护执行（7.0.25起修正）。原厂双曝光拍摄与融合链继续负责成像。这与 LV 中每两张一轮的叠加双重曝光是两个功能。

`tests/display/test_dual_exposure.cpp` 使用模拟原厂接口验证按钮、曝光差、真实快门表、边界和失败回退；不代替传感器曝光或融合图像的实机验收。

## 通用几何测试

`src/display/include/iq4/display_mask.hpp` 和 `src/display/lib/display_mask.cpp` 是独立的主机几何库，验证仿射映射、裁切、遮罩覆盖和输入不变。它们不是上述机内适配器的替代入口。在项目根目录运行：

```sh
sh src/display/build_host.sh
```

测试使用生成的图案和软件画布，不读取私人照片或操作相机。当前机内代码还需要对应的原厂指令、对象布局与接口绑定检查；主机几何通过不能证明机内显示、旋转或全部缩放组合已验收。
