# JPEG 接口与许可

照片输出提供原厂4K和完整RAW小倍率24MP两条渲染路径，使用原厂JPEG接口，质量为100。XQD Storage 可选择 IIQ Only、JPEG Only、IIQ+JPEG；SD 的 Primary、Archive、Overflow 与 JPEG 策略由同一存储路由计算。当前不开放8K、全尺寸JPEG或LUT。

普通 JPEG 与叠加合成图都使用处理后的 RGB 图像进行 JPEG 编码。保留的 IIQ 继续走原厂 RAW 校正、位深和压缩流程。JPEG Only 仍需原厂 RAW 成像中间结果，只有全部要求的 JPEG 成功发布后，才允许清理本次准确识别的临时 RAW；失败保留 RAW。

当前生产源码主要位于 `tools/firmware/capture_capacity_70/storage_runtime.cpp`、`stock_storage_router_55/`、`jpeg_only_retire_75/` 、`double_exposure_core_75/`、`jpeg_8k_80/`（当前4K/24MP）与 `tether_jpeg_97/`。实际编译源由 `tools/repro/recipes.json` 确认；完整构建见项目根目录 `BUILD.md`。

本目录保留 `bounded_jpeg.h` 及 libjpeg-turbo 的公开结构头，供经过绑定校验的原厂 C 接口使用。它们不会自动查找函数地址，也不能自行证明设备 ABI。原厂二进制库由用户提供的精确固件在本地取得，不随公开源码分发。

公开头及许可来自 libjpeg-turbo 1.5.3。固定源码包 SHA-256：

```text
b24890e2bb46e12e72a79f7e965f409f4e16466d00e1dd15d93d73ee6b592523
```

保留 `docs/third_party/libjpeg-turbo-LICENSE.md`、`docs/third_party/README.ijg` 及各头文件版权声明。目标 JPEG 结构配置用于已核对的原厂接口布局，不能用于推断其他固件的兼容性。

This software is based in part on the work of the Independent JPEG Group.
