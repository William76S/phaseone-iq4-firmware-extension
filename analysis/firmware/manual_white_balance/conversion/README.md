# 转换上下文、尺度和边界

本研究闭合的调用合同及实现建议见 [README_conversion.md](../../../../tools/firmware/manual_white_balance_84/README_conversion.md)。它继续约束于原厂 `P1Linux 6.03.21` 的完整 SHA-256，未连接设备，也未执行原厂程序。

新增静态证据：原厂 IFM/图像处理 holder 中的转换器桥接；启动校准因子唯一直接 setter；不分配资源的局部上下文构造；AutoWB float tint 缩放；RGB min 归一；单色表退化与四张彩色表的扩展界面数值筛查。报告只记录原厂表身份、节点数、退化判断与网格摘要，不发布完整原厂系数。

```sh
python3 analysis/firmware/manual_white_balance/conversion/inspect_contract.py \
  --output analysis/firmware/manual_white_balance/conversion/CONTRACT.json
```

`CONTRACT.json` 为静态检查和 host 数学筛查；`HOST_CONVERSION.json` 增加生产 helper 的 host fixture 验证。两者都不是机内功能或设备验收。
