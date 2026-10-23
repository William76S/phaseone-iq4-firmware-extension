# IQ4 7.5.17 · 2026-10-23

P1Linux/IQ **7.05.17**，System **9.05.17**。

## 修复

- LUT恢复时验证配置和色表的完整配对，保留最后有效备份；损坏的私有普通记录安全隔离，恢复后可关闭LUT。
- 使用三个缓存槽，修复最终目录同步失败后切换其他LUT持续失败的问题。兼容读取7.5.16配置。
- LUT扫描、导入和设置完成后通过原厂UI队列刷新菜单，更新列表滚动范围、状态和勾选。
- 仅原厂类型0识别为XF；修复其他机身可能误显示蓝色防闪烁提示。

LUT库位置仍为存储卡根目录`LUT`文件夹，设置入口为“实时取景设置 → 色彩LUT → LUT库”。所选LUT、应用范围和强度正常重启后恢复。[用法](features/color-lut.md)。

## 验证

源代码、目标固件、主机故障注入和内存检查的结果见[验证目录](verification_7.5.17/README.md)。未连接或刷写相机；实际断电恢复与触屏行为仍待设备验收。JPEG像素算法、质量100及RAW/Black Ref流程保持。

三缓存槽可能使用旧7.5.16不认识的第三槽；降级时LUT选择可能无法恢复，已保存照片不受影响。

## 下载

[GitHub固件附件](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.5.17/IQ4_7.5.17.fwp) · [Release](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/tag/v7.5.17) · [审查详情](reviews/2026-10-23-lut.md)

文件大小：15,126,123字节。SHA-256：`d891839250b7d76c46ae2e86a20bcfcca4d3e85ff061da42d91cbf692ae2a9a5`。

## English

Fixes complete LUT configuration/cache recovery, retry after failed final sync, queued native-menu refresh after asynchronous operations, and XF body classification. Existing LUT scope, quality100 JPEGs and RAW/Black Ref processing are retained. Host and binary checks are distinct from pending camera validation.
