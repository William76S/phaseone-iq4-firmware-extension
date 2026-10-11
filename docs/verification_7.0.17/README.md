# IQ4 7.0.17 验证

- [原厂调用与数据来源](../../analysis/firmware/wb_pick_readout_88/README.md)及[精确调用合同](../../analysis/firmware/wb_pick_readout_88/NATIVE_CONTRACT.json)：两个新增callsite分别处理LV的三float返回和回放持有句柄内的有效RGB。自动保存Off仍经过这两点。
- [后端主机检查与链接后pins](../../analysis/firmware/wb_pick_readout_88/HOST_BACKEND.json)：额外观察不调用设置setter/备份/队列通知，不保留原厂图像指针。模式切换不替换记录，重启清空。
- [29组正式主机回归](CURRENT_HOST_TESTS.json)通过，涵盖新增只读菜单、取样精度/失败/来源、旧WB事务、JPEG与RAW/Black Ref分类、遮罩与录像；[57工具测试](TOOLS_TESTS.json)通过。
- [完整开发构建](SOURCE_BUILD.json)与[默认复建](REPRODUCIBILITY.json)各174对象、100 hooks、1022个原厂窗口；每个对象及User/FWP一致。
- [最终身份](FINAL_VERIFICATION.json)。同一macOS源码根的两次构建，不是独立克隆、Linux或真实相机验证。

本轮未访问相机。待机内验证：两个原WB设置入口、中英文标题/状态、LV和回放取样、自动保存Off/C1/C2、预设/Manual切换后仍保留上次值、正常关机重启清空。读数是原厂传感器模型的近似逆转换，不代表独立测色或与其它软件相同的色调刻度。
