# Live View：LUT计算优化与数码变焦居中修复

2026-10-26，交付7.6.2。用户报告开启LV LUT后持续掉帧，切到仅JPEG恢复；另在未启用LUT时，44×33、135、APS-C取景依次向右下偏移，大片区域变黑。这是两个独立问题。本轮只离线修改、主机验证和打包，没有操作相机；用户原始照片不收入公开证据。

## 数码变焦接入依据

原厂偏移setter `0x4c4a10` 调用 `0x4c4ce8`，将偏移限制在 `[-limit,0]`。范围位于偏移对象+0x10/+0x14，即LV+0x120；Native适配时常为0。旧扩展改变缩放和负偏移，没有同步范围，所以期望的居中偏移实际被夹成0。原厂 `0x51f098`、`0x51f8a8` 会先通过 `0x4c4b84` 设置 `max(0,trunc(full_dimension/scale)-viewport_dimension)`，扩展现在采用相同顺序。新增完整setter/clamp原字节约束，设置后读回；失败回滚旧缩放、偏移和范围。原生/录像旁路保留。

旧主机替身仅存储请求偏移，旧坐标模拟也直接提供期望偏移，均未执行真实clamp，因而漏检。新回归模拟真实范围约束；同一新测试旧实现失败、修复后通过。另执行原厂ARM64的范围setter、clamp、偏移setter/getter和映射器，覆盖三档、全/半尺寸两种源共12组前后对照。bounds/config查询仍用替身，不等同整机运行。

以14204×10652、800×480视口为例，APS-C应使用(-421,-376)偏移，旧原厂实际读回(0,0)，区域落到(459,375)至(1182,855)，屏内只剩约341×105。修复后落到(38,-1)至(761,479)。另外两档也居中；整数舍入容许1–2像素。适配保留所选画幅比例，不拉伸，保存文件不因数码变焦裁切。

## LUT方案与资源

输入/接口保持已有LCD ARGB8（内存A,R,G,B）、800像素stride、有效矩形；只改现有LCD颜色变换。JPEG继续原三线性插值与照片快照，RAW/Black Ref和视频源不经过本缓存。

先在导入/设置/恢复的工作线程，按所有256个R输入精确预计算三线性插值的R轴结果；仍按原顺序计算G/B，结果不近似、不降采样、不跳帧。再加4096项精确RGB+强度缓存，模型独立、64位原子发布，命中才直接复用颜色。前两行命中率低于50%时，剩余画面跳过此缓存；65点表另退回原紧凑表，减少高噪声随机读大表的成本。

| 表尺寸 | R轴缓存+颜色缓存额外字节 |
| --- | ---: |
| 17 | 920576 |
| 33 | 3378176 |
| 65 | 13011968 |

所有活模型共用26MiB上限；原表内存另计。构建有单生成者，指针完成后才发布，照片/帧持有的引用保护生命周期；每帧不分配、不解析。内存不足或预算满仍执行原精确算法。仅JPEG导入不建LV缓存；已建缓存随对应模型保留，直到最后引用释放。二进制持久格式不变。

## 验证与性能

- `EXACT.json`：2/33/65点非线性随机表、非默认DOMAIN、1/25/50/75/99/100强度，每组覆盖全部16777216种RGB8颜色，18组输出逐字节相同。JPEG入口独立抽查相同；不是任意CUBE浮点值的形式化证明。
- 正式 `lut_lv_cache149` 回归：不同强度/颜色复用、alpha/矩形边界、OOM、预算释放、同时准备/选择和旧模型生命周期；ASan/UBSan通过。
- `NATIVE_GEOMETRY.json`：原厂ARM64指令模拟；`ZOOM_REGRESSION.json`：有真实clamp的前后负对照。
- `OBJECT_CHANGES.json`：只改变207（数码变焦）和208（LUT核心），其余208对象一致。

`HOST_PERFORMANCE.json` 是macOS arm64合成画面800×480、100%强度、13次中位数，不是IQ4帧率：33点彩色渐变2.784→0.991ms、带轻噪声渐变2.840→2.044ms、纯随机3.348→2.601ms。65点渐变2.751→0.956ms，但纯随机3.370→3.642ms，轻噪声渐变基本持平。没有声称所有LUT/画面都更快；实际缓存、内存带宽和LCD调度仍需上机测量。

## 复现

在仓库根目录运行正式 `python3 tests/run_current.py`。主机编译需C++17、`-O2 -ffp-contract=off`，macOS需要SDK C++头路径。独立像素比较脚本需要NumPy，接收包含 `before.dylib`（7.6.1核心）和 `memo.dylib`（本版核心）的目录：

```sh
python3 analysis/firmware/lv_lut_zoom_149/check_exact.py --libraries PATH --output /tmp/lut-exact.json
python3 analysis/firmware/lv_lut_zoom_149/bench_lcd.py --libraries PATH --output /tmp/lut-timing.json
python3 analysis/firmware/lv_lut_zoom_149/check_native_geometry.py --original analysis/firmware/extracted/P1Linux_6.03.21.bin --output /tmp/zoom-native.json
```

`CORE_CHANGE.patch` 保留7.6.1→7.6.2精确核心差异；反向应用到本版副本可恢复基线，不需要更改当前生产源。原核心/候选哈希见 `IDENTITY.json`。独立共享库使用相同头文件；测试函数无需连接设备服务。原厂模拟需Unicorn，部分macOS环境需要允许本地JIT；它不访问相机。

待实机：同一LUT/场景的开关帧率、三档画面居中、菜单展开/收起、触摸平移与退出录像恢复；同时开遮罩/LUT，拍后进入回放，再回LV。JPEG颜色与RAW保存应保持此前行为。
