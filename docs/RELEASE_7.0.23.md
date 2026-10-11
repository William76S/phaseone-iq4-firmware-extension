# IQ4 7.0.23：拍摄后俯仰校正

2026-10-12 · P1Linux/IQ **7.00.23** · System **9.00.23**。

开启LV左侧建筑图标后，新拍普通JPEG会自动做俯仰透视校正，**不做滚转校正**。长按设置镜头焦距，105mm保留。页面更名“透视校正 / Perspective Correction”，增加“上张JPEG / Last JPEG”处理结果；不再显示“仅预览”。LV本身仍显示原图和辅助框。

## 试用

1. 建议先用IIQ+JPEG保留对照，JPEG尺寸可选4K或24MP。
2. 相机正常横向，移轴归零；长按左侧建筑图标，选实际镜头焦距，再短按图标点亮蓝点。
3. 对有竖直线条的场景适度向上或向下仰俯拍摄，等待保存结束。在子菜单看“校正JPEG已保存”，对比同张RAW和JPEG。
4. 有意少量滚转再拍，滚转倾斜应保留。不要把镜头畸变当作透视校正失败。

首版限定150MP14204×10652源、正常横向原厂旋转0、俯仰±35°及零移轴针孔模型。保持输出宽高，裁切到有效区域会减少视野。RAW、Black Ref、录像及独立DE合成图保持原路径。历史文件不借用当前角度；功能关闭回到原JPEG。设置仅本次开机有效，重启默认关闭并清空焦距。

## 处理与失败

原厂每张照片已携带拍摄metadata俯仰。扩展将其与本次收据、焦距、开关冻结，不读取后来移动相机时的LV角度。原厂处理RGB完成后，独立缓冲做有界双线性校正，再交原厂质量100编码器。没有新增卡租约或线程。任何未完成校正/保存不发布部分JPEG；JPEG Only沿现有保护保留RAW。

新增校正会有额外内存和处理时间；最大额外RGB约72.1MB。机内实际额外延迟尚未测量。首次实机前没有声称方向、画质或24MP峰值内存已验收。

[安装包与恢复](../deploy/iq4_7.0.23/README.md) · [验证证据](verification_7.0.23/README.md) · [接口与限制](../tools/firmware/perspective_90/README.md)

## English

The left LV building switch now enables automatic pitch-only perspective correction of newly captured ordinary4K/24MP JPEGs. Hold to set lens focal length, including105mm. Each photo uses its native copied pitch and an identity-bound receipt; later live pose changes are ignored. Roll and RAW are unchanged. The same output dimensions are retained with an inscribed crop. Initial scope is150MP normal landscape, zero shift and +/-35° pitch; settings reset at boot. DE composites, existing files and live pixels are not warped. Processing/publication failure retains RAW. Host and instruction-emulation checks pass; camera direction, image quality, latency and memory acceptance remain pending.
