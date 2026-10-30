# IQ4 7.5.20 测试固件

2026-10-24；P1Linux/IQ7.05.20，System9.05.20。

本包降低FA／原厂Dual EXP无倒计时时的界面校验开销，保留7.5.19所有功能。
不改变帧数、曝光、传感器／FPGA时序、RAW、黑参考和调频保护。
安装后无需开启新菜单；实际速度或温度收益尚待设备测试。

沿用已匹配IQ4基线和原厂更新流程，本包仅替换Linux User，不更新XF、内核或FPGA。
基线和8.03.3混合使用范围见根目录BUILD.md；正常开机后的回装不等于已证明启动失败恢复。
固件与两次完整构建一致，尚未相机实测。

FWP：15,202,827bytes；SHA256：
`8861aec8582921089a3db3f7591e07ddb561cccdad87d80aed48c8f3917a2368`。

详情见`docs/RELEASE7.5.20.md`与`analysis/firmware/frame_averaging_145/README.md`。
原有第三方许可保持；Halation来源见HALATION_NOTICE.md和Ricoh-GRMod-GPL-2.0.txt。
