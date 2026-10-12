# IQ4 7.0.29验证记录

2026-10-13，新增Delay Capture数值编辑器。该目录记录静态、主机和完整源码构建，**没有本版设备安装、显示或时序验收**。

- 两个独立输出目录、同一源码根，各重编译182对象；逐对象、User、FWP一致，见[SOURCE_BUILD.json](SOURCE_BUILD.json)。不是独立克隆或Linux复现。
- [原件检查](ORIGINAL_PIN_CHECK.json)：1222窗口及118 hooks，所有校验通过。
- [正式主机用例](CURRENT_HOST_TESTS.json)：43组通过；新增backend/UI覆盖0–30秒、原参数身份、通知/读回、两个入口、草稿/Apply/退出重开、边界及晚回调。
- [工具检查](TOOL_TESTS.txt)：61项通过。
- [原厂延迟语义检查](DELAY_NATIVE_CHECK.json)与[后端窗口](DELAY_NATIVE_WINDOWS.json)：29原件窗口、5组运行期窗口；原定时流程未修改。
- [UI契约](DELAY_UI_WINDOWS.json)：两处原leaf构造、42原件窗口，原数值控件与触屏stepper、同页Apply观察者。控件替身不证明LCD显示。
- [交付身份](FINAL_VERIFICATION.json)绑定版本、源码与主机记录；安装物见[安装目录](../../deploy/iq4_7.0.29/README.md)。

User：14,641,752字节，SHA-256 `fbe4de6165e14edb9dc61f6c3e88a45c7741ccc2ff71773150bcefad83ca4e14`。
FWP：14,642,827字节，SHA-256 `ad37fb899472acb887452f1707652d6d20d513e78b7761055a5724492cae0576`。

实际设备待确认：两入口的布局与触摸/实体键、关闭/30秒、未应用退出、原RAW与Black Ref、正常关机与重启保存。原厂RemoteCapture对≤1000ms有特殊分支，未改原定时器，也未实测逐档曝光延迟。7.0.28空模板联机成功仍保留于其历史记录，不推广为本版结果。
