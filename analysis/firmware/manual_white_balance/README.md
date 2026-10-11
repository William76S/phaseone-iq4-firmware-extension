# 原厂色温与色调转换静态检查

本页记录最初的只读转换研究。7.0.12已将其接入[生产模块](../../../tools/firmware/manual_white_balance_84/README_backend.md)，两处原WB入口共享Manual设置；当前源码、完整构建与设备待验收状态见[功能指南](../../../docs/features/manual-white-balance.md)。下列静态记录本身不证明机内执行。

[功能接入范围](../../../docs/features/manual-white-balance.md) · [C1/C2/C3 参数后端](BACKEND.md)

此目录回答一个有限的问题：原厂 IQ4 User 应用是否已有色温、色调与白平衡分量之间的转换，能够作为手动白平衡设置的后端研究起点。

结论是存在。原厂应用中有按传感器类型选择的白平衡节点表，以及双向转换函数。已检查的消费者把三个分量转换成 `R/(R+G+B)`、`B/(R+G+B)`，再从转换结果恢复三个分量。因此，这里的原厂 `XY` 命名不能直接理解为 CIE 色度坐标。

色温范围由当前原厂表的端点检查；色调参数是内部浮点偏移，尚未确认其与 Capture One 或其他相机显示刻度的对应关系。表本身的端点不能直接成为新设置界面承诺的范围。现有转换也不等于已接通拍摄、LV、JPEG 或持久配置：这些连接必须分别追踪与验证。

运行只读检查：

```sh
python3 analysis/firmware/manual_white_balance/inspect_conversion.py \
  --output analysis/firmware/manual_white_balance/NATIVE_CONVERSION.json
```

脚本只使用 Python 标准库，并要求本地原厂 `P1Linux_6.03.21.bin` 的完整大小和 SHA-256 完全匹配。它检查十个有限指令窗口、八处原厂调用和五组表的节点顺序，不执行原厂程序、不访问相机、不修改固件或设备校准，也不发布原厂表的完整系数。

`NATIVE_CONVERSION.json` 中的 ABI 是静态观察到的函数调用约定；它不是公开的相机属性设置接口。当前结果属于静态分析与主机读取检查，不能作为新功能的机内验收。
