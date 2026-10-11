# IQ4 7.0.14 验证记录

本版只进行了静态、主机和局部原厂AArch64指令仿真，没有连接相机。不能把下列记录作为实际显示、WB输出、重启保存或恢复验收。

- [源码构建](SOURCE_BUILD.json)：两个新输出目录，各174个对象从当前源重编译，User/FWP逐字节一致。98个调用点、1015个原件窗口通过；不是独立克隆/Linux验证。
- [当前主机回归](CURRENT_HOST_TESTS.json)：29组通过；手动WB UI含15个进程场景，补充数值字体、原厂触屏控件、草稿/Apply隔离、C1/C2/旧C3目标和提示短按/遮挡/重复事件。RAW/Black Ref相关用例保留。
- [UI原件合同](MANUAL_WB_UI.json)：7个UI调用点与53个原厂窗口。[最终User检查](MANUAL_WB_LINKED_GATES.json)检查129个WB运行时窗口与显示/网格分支；完整构建另外核对所有98个hook。
- [原厂指令仿真](NATIVE_UI_EMULATION.json)：证实字体0被拒绝、字体5进入文字绘制阶段，原厂触屏事件正确分派加减，键0是原厂短按返回。字体像素、设备显示和色彩转换没有在此执行。
- [提示按键合同](WARNING_KEY_CONTRACT.json)：本扩展提示页独立的短按接口；保留原厂模式限制与其它提示页。
- [用户旧版反馈](DEVICE_UI_USER_REPORT_7.0.13.json)：手动父页有内容，数值页空白，吸管仍有手动目标；此前主机检查遗漏真实字体条件。
- [工具检查](TOOLS_TESTS.json)：57项通过。

[最终打包收据](FINAL_VERIFICATION.json)和[安装物校验](../../deploy/iq4_7.0.14/SHA256SUMS)绑定本包；[修复说明](../../analysis/firmware/manual_white_balance_ui_fix_86/README.md)记录根因与边界。原厂转换和Custom3后端本次未改，旧静态记录保持原版本，当前主机用例已重跑。
