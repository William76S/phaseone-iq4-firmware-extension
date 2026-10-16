# 7.1.20验证范围

本版修复JPEG裁切与透视校正的四项任务交接／状态问题；本轮未访问或刷写相机。

- [双源码构建](SOURCE_BUILD.json)：196对象逐一、User和FWP相同。两套生成目录来自同一macOS源码根，不是独立克隆或设备启动证明。
- [原件校验](ORIGINAL_PIN_CHECK.json)：159 hooks、1572窗口通过。原厂输入、RAW/Black Ref hooks和原有几何实现保持。
- [正式主机检查](CURRENT_HOST_TESTS.json)：60组全部通过。JPEG worker120场景，新增锁忙重试、渲染阶段禁止读取收据、缺记录两种格式拒绝、4K／24MP横竖PC后crop与超角回退像素检查。
- [收据、联机和并发状态](../../analysis/firmware/jpeg_pc_fix_114/RESULTS.json)：217收据场景，单次入队读取、原子交接、同照片状态ID、旧任务排序；包含真实状态模块的ASan／UBSan／TSan及路由TSan。
- [工具检查](ADDITIONAL_HOST_CHECKS.json)：61项全部通过。最终User另通过既有[10组182运行期窗口](../../analysis/firmware/jpeg_pc_fix_114/DELAY_RUNTIME_PINS.json)及[60收据窗口／13调用／2别名](../../analysis/firmware/jpeg_pc_fix_114/RECEIPT_RUNTIME_PINS.json)。

测试使用原厂调用和编码边界的主机替身。组合像素检查与共享PC重采样参考比较，不是独立光学精度测试；没有在相机执行RAW像素算法，也没有测实际动态范围或24MP可用内存。旧版设备反馈不代替本版验收。

下一步按[本版检查](../RELEASE_7.1.20.md)验证实际横竖4K／24MP、JPEG Only／IIQ+JPEG、联机、关机与重启。IIQ+JPEG配对回放可显示原RAW，应以实际JPG确认校正和裁切。
