# LV绘制与快捷入口运行时校验

本模块使新增显示功能在保留原厂窗口校验的同时，识别本项目已有的精确挂接。`pins_compat.h`按原地址、原指令和本次链接目标核对BL；不跳过范围，也不允许任意改动。

- 快捷入口：`0x4abf7c`是构图辅助线dispatch，`0x4e12f8`是JPEG Only模式门控。后者位于通用弹窗显示函数，遗漏它会让遮罩、录像、叠加及透视辅助的共用pins失败。
- 红框：`0x51dea4`是构图辅助线bounds，与快捷入口分开验证。

`test_pins.c`属于正式主机用例，覆盖原指令/目标/范围验证和受影响窗口逐字节负对照。`fixture.h`同时包含两条真实快捷入口挂接，不能只用干净原厂窗口替代当前构建。

最终构建还须执行：

```sh
python3 tools/firmware/display_pin_compat_77/check_linked_shortcuts.py --user build/repro7.0.20/linked/P1Linux_RatioMask_JPEG_7.00.20.bin --link-report build/repro7.0.20/linked/LINK_REPORT.json --out build/linked-shortcut-pins.json
```

检查器在主机编译并执行生产C校验，用最终User读取的窗口和链接报告中的真实目标作为输入，核对17个共用快捷入口窗口及17个透视窗口。另执行旧逻辑以复现漏项。它不执行相机UI、动态加载器、相机控制或触控操作，不能声称实机已验收。版本与路径换成目标构建的实际值。
