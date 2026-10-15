# 7.1.18验证范围

本版为新拍JPEG加入独立比例裁切。没有连接或刷写相机；以下结果均属静态或主机验证。

- [源码构建](SOURCE_BUILD.json)：196对象开发／默认两次完整源码构建逐对象、User、FWP一致；同一macOS源码根的两个新输出目录，未声称独立克隆或设备启动验收。
- [原件检查](ORIGINAL_PIN_CHECK.json)：159 hooks、1572原件窗口通过；未增加原厂图像处理hook。语言分发已包含新私有标题1270。
- [正式主机用例](CURRENT_HOST_TESTS.json)：58组全部通过。裁切几何包含6003像素网格、横竖/奇数边界、容量／溢出／重叠、Off逐字节保持；JPEG worker新增14个场景（总104个），覆盖4K／24MP、XPan／16:9／方形、Archive／JPEGOnly、拍摄策略冻结、透视、内存／编码／写卡失败和释放。收据201组验证政策身份、RAW文件保留、分类和生命周期；联机包含比例、方向、ACK重试及实际编码尺寸。
- [菜单／配置](../../analysis/firmware/jpeg_crop_112/MENU_SETTINGS_CHECKS.json)：真实菜单回调、双语标题和原生语言owner链，默认不写、全部九选项、备份／未知记录保护及写入故障通过。
- [实际JPEG回放](../../analysis/firmware/jpeg_crop_112/REPLAY_REVIEW.json)：36个实际JPEG文件，覆盖4K／24MP、关闭+八比例、横竖，经过production probe、冷目录登记、缩略图、LCD和放大熵解码。卡租约、对象／路径映射是主机替身。
- [附加检查](ADDITIONAL_HOST_CHECKS.json)：61项构建／导航工具测试；最终User另通过既有延迟／待命10组182窗口和收据60窗口／13精确调用／2别名检查。

## 行为和未验证边界

JPEG裁切为独立私有缓冲，Off保持原像素入口，裁切不缩放。普通JPEG先完成透视处理；卡与联机沿用同一张冻结选择。两张叠加保留全幅参考／混合，最终合成按第二张策略裁切。RAW／Black Ref和原厂成像处理未改；JPEGOnly仍需必需JPEG全部发布成功后才清理准确临时RAW。失败保RAW，不把未裁结果当成功。

IIQ+JPEG同名时仍使用原RAW节点回放，可能显示完整RAW画幅；实际JPG按裁切保存。JPEGOnly独立节点使用JPEG实际尺寸。设备菜单可见性、实际像素、重启持久化、卡／联机／回放／删除与24MP额外缓冲峰值仍待本版实机确认。现有Capture One命名兼容边界不因本功能消失。

[使用与试测](../RELEASE_7.1.18.md) · [实现入口](../../tools/firmware/jpeg_crop_112/README.md)
