# IQ4 7.0.18 验证

- [29组正式主机回归](CURRENT_HOST_TESTS.json)与[57工具测试](TOOLS_TESTS.json)通过。新增用例覆盖10／50／100 K、0.1／0.5／1、负零附近显示、极限长按饱和、双菜单独立所有权、共享选择、Apply互斥及RGB变化后缓存失效。
- [转换检查](MANUAL_WB_CONVERSION.json)：原厂29指令/22窗口保持；host fixture确认新细步进传入原厂函数的参数和比例。报告中的18,544组合仍是历史100 K／1粗网格，不能视为细网格穷举或AArch64执行。
- [后端检查](MANUAL_WB_BACKEND.json)与[UI检查](MANUAL_WB_UI.json)核对最终User的运行时准入；原值备份、回滚及SettingsHandlers队列约束保持。
- [开发构建](SOURCE_BUILD.json)和[默认复建](REPRODUCIBILITY.json)各174对象、100 hooks、1022原厂窗口检查通过；逐对象与User/FWP完全相同。[精确身份](FINAL_VERIFICATION.json)

没有相机访问。主机端口替身没有执行相机原厂算法或显示真实画面；本次开机的精确草稿缓存不证明跨重启数值或原厂存储确认。需机内验证两处入口、中英文、短按与长按，以及细调后的LV/JPEG/新拍IIQ效果。步进配置明确为RAM选择，重启回到100 K／1。
