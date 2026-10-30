# IQ4 7.5.19 测试固件

2026-10-23；P1Linux/IQ7.05.19，System9.05.19。

安装物为本目录`IQ4_7.5.19.fwp`，只替换原厂Linux User应用。
沿用已匹配的IQ4基线及原厂更新流程；不包含XF、内核或FPGA更新。
完整输入与兼容范围见根目录BUILD.md。正常启动后的回装流程不等于已证明启动失败时独立恢复。

本版增加**存储设置 → 胶片颗粒**，强度关闭／弱／中／强，大小细／粗，正常重启保留。
建议先选细、弱。只应用于最终JPEG；R+J回放保留RAW预览，JPEG Only回放显示效果。
保留7.5.18的Halation/Bloom，但它们依旧没有LV效果且各自的设置仍是RAM状态。

78组334次主机用例、两次完整构建、原件窗口与ARM64模拟检查通过，尚未相机实测。
详细操作与限制见`docs/RELEASE7.5.19.md`、`tools/firmware/film_grain_143/README.md`。

FWP：15,202,715bytes；SHA256：
`faf6eb3583db34c4bdc9b1fbdf68e21bed5b967aaec3ed0e2cdc9138424b8bae`。

原有第三方许可保留；Halation来源见HALATION_NOTICE.md和Ricoh-GRMod-GPL-2.0.txt。
颗粒为本项目原创GPL-2.0-only源码，位于`tools/firmware/film_grain_143`。
