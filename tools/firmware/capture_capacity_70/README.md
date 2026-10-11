# JPEG卡保存与剩余张数

此目录包含普通JPEG的存储运行期、XQD/SD输出联动与容量估算。当前7.0.10生产尺寸为 **0=4K、2=24MP**，JPEG质量100；原厂JPEG属性继续使用native enum1。历史目录和符号编号不是固件版本。

## 存储运行期

[storage_runtime.cpp](storage_runtime.cpp)冻结准确普通拍摄收据的输出、尺寸、卡路由和策略代次。4K保持原厂渲染/保存；24MP调用一次完整RAW小倍率请求，验证实际长边5660后使用原厂编码和必需卡发布。失败保留RAW；JPEG Only清理必须等每个必需JPEG成功关闭并发布，Black Ref、校准和未知身份排除。

4K耗时仅观察准确新拍普通收据及匹配原厂job，不修改原厂请求、pixel packer、成像或完成结果。24MP打包优化和无旋转最终描述符交换由[jpeg模块](../jpeg_8k_80/README.md)负责，完整consumer fence前不交换/释放像素。耗时结果冻结mode，foreign/replay/不匹配任务排除；计时页同时支持4K/24MP。

两张叠加合成固定4K，24MP另取独立缩小副本；不原地改普通JPEG或RAW。Capture One的JPEG联机下载、通知及无卡输出未接通，卡上发布不等于主机接收。

## 容量与配置

[runtime.cpp](runtime.cpp)只为4K/24MP两种有效尺寸记录本次开机最大JPEG样本。无样本或未知状态采用保守预算，临时RAW及4K合成另预留；原厂拍摄准入保留。剩余张数是估算，不证明某张卡能完成下一次发布。

经完整校验的旧v1尺寸记录choice1只读归一到4K，启动时不重写。以后成功保存choice0/2才原子更新并备份原记录；保存失败不发布新的选择/策略。缺失/读取失败默认4K，陌生记录拒绝覆盖。原始布局及校验见[size_settings](../jpeg_8k_80/size_settings.c)。

## 验证边界

正式主机入口为 `python3 tests/run_current.py`，实际组数以[当前清单](../../../tests/current_host_cases.json)为准。用例覆盖策略冻结、两桶容量、24MP路由、准确4K计时、必需多卡发布及失败保RAW；原厂RAW算法、真实UBIFS、卡故障与时序仍需精确版本设备验收。本轮agent只离线开发，7.0.10没有实机速度结果。
