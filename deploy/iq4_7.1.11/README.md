# IQ4 7.1.11 安装包

日期：2026-10-15。P1Linux／IQ：7.01.11；System：9.01.11。

修正竖拍透视保存时过早读取照片方向的问题，原厂图库准备完成后冻结方向一次；超出可校正范围时保存正常JPEG，明确显示“超出范围：已保存普通JPEG”。24MP已完成渲染后的真实失败不再无限重试，清理锁争用保留准确票据供后续退场。元数据／身份、缓存、取消或真实写卡失败继续保RAW，不伪造成功。

安装文件：[IQ4_7.1.11.fwp](IQ4_7.1.11.fwp)，14,773,347字节。

SHA-256：`cdecea9061094af790df9ebf2548a227ca834dbea2ca5d2848bcc10c19137fac`。

匹配原件为XFSystem8.02.0中的P1Linux6.03.21，仅替换Linux User。未安装内核／FPGA／机身组件；原厂8.03.3的变化及未验收混合组合见[基线比较](../../analysis/firmware/baseline_803_95/README.md)。

沿用原厂卡载方法与供电要求。升级后确认P1Linux版本，检查两侧竖拍24MP的保存／回放／正常关机，再按[使用说明](../../docs/RELEASE_7.1.11.md)检查范围外普通JPEG。双完整构建一致、主机检查通过，本轮未连接相机；这些实机行为仍待确认。[验证](../../docs/verification_7.1.11/README.md)

正常启动时可按原厂流程回装合法取得的匹配完整原厂包；这不证明User无法启动时具备独立恢复路线。未更改设备配置、安全记录或校准。

第三方许可原文保留在本目录。This software is based in part on the work of the Independent JPEG Group.
