# IQ4 7.5.13 · 2026-10-22

P1Linux/IQ **7.05.13**，System **9.05.13**；只替换Linux User应用。

将3D CUBE文件改名为`LUT.cube`并复制到XQD或SD卡根目录。进入 **Live View Settings → Color LUT／色彩LUT**，选择从对应卡导入。导入成功默认以100%强度应用于LV和JPEG，可改为仅LV、仅JPEG、关闭或调整强度。

本测试版的导入表和开关为RAM状态，重启后需重新导入以处理新照片。已保存的JPEG像素包含LUT效果，独立JPEG回放不依赖LUT文件；R+J组合仍可能显示原厂RAW预览，本版不对RAW预览染色。视频文件不应用LUT。

按既有原厂卡载流程安装`IQ4_7.5.13.fwp`，确认P1Linux为7.05.13。请用自己的LUT确认LV、4K/24MP JPEG及重启后的独立JPEG回放。不要把主机测试当作实机验收。

原厂基线、8.03.3混合配置及恢复限制沿用项目说明。正常启动后可通过原卡载流程回装已保留版本；应用无法启动时的独立恢复未验证。本包不包含完整原厂系统。

FWP SHA-256：`f372065926fade68d977c969b9b87b33d24f20d6103a5ce43f1b5c8928442c70`。

[详细说明](../../docs/RELEASE7.5.13.md) · [验证](../../docs/verification_7.5.13/README.md)
