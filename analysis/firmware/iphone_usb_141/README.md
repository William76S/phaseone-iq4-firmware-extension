# iPhone USB 模式：原厂内核约束

本轮要实现独立的 iPhone USB 联机模式，关闭时继续使用原厂电脑联机。
菜单应接到**网络设置 → USB 模式**，选项为**原版／Original**与**iPhone**，
不归入系统设置。这个入口目前只是产品要求，尚未接入固件。

**当前结果：未完成，也没有生成新的 iPhone 固件。** 当前交付仍为7.5.17。
直接用原厂 FunctionFS 加 CDC-ECM／NCM 网卡的方案被实际内核拒绝；
只有通用 USB 接口和 TUN/TAP 支持，并不足以实现这条路线。

## 已验证的具体原因

证据绑定仓库原件的 Boot 4.00.13、Linux
`4.19.0-p1-iq4-82477-gff46069`，不是所有 IQ4 内核的泛化结论。
[EVIDENCE.json](EVIDENCE.json)包含原件哈希、内核函数范围、配置、设备树和模块清单。

- 原厂打开 FunctionFS、ConfigFS 和 TUN，但没有编入外设侧的
  ECM、NCM、RNDIS、EEM，也没有附带这些网卡功能的可加载模块。
- `ffs_do_descs`在内核偏移`0x531fc8`，内联的描述符类型检查不接受
  CDC 必需的`CS_INTERFACE (0x24)`。主机上执行原厂 ARM64 指令，
  ECM／NCM 的控制接口加 CDC Header 均返回`-EINVAL`。
  普通接口加两个批量端点作为正对照通过。
- 内核确实带了**主机侧**CDC Ethernet／NCM驱动。这表示相机作为 USB
  主机时能使用相应设备，不能据此声称它可以向 iPhone 提供 USB 网卡。
- 使用中的设备树把该控制器设为`peripheral`。
  `__dwc3_set_mode`只在配置为`OTG`时执行角色切换；离线指令执行确认，
  在当前 peripheral 配置下请求 host 会直接返回，不改对象。
  debugfs 中存在 mode 文件不等于这项切换已经可用。

## 尚可研究、但没有验证的路线

1. **匹配原厂内核的独立 ECM／NCM 模块。** 模块加载机制存在，但当前没有
   找到匹配的原厂内核源码／构建树。内核没有启用 MODVERSIONS，版本字符串
   匹配不会验证结构布局；不能用改 vermagic 或强制加载代替 ABI 核对。
   补齐驱动之后仍需完成原厂 USB 管理器交接、网络发现、拍摄／传输忙时保护和失败恢复。
2. **FunctionFS + EEM + TAP。** EEM 接口不需要被拒绝的 CDC 功能描述符，
   本轮通过了原厂描述符语法检查。但这只是解析测试，尚无当前 iPhone
   识别 EEM、Capture One 发现相机的证据。Apple 的 macOS EEM 源码不能证明
   iOS 支持；不据此生成一个标称已兼容 iPhone 的菜单。
3. **修改 USB 角色或 Boot。** 不属于现有 User 应用补丁的已验证范围，
   还涉及板级 USB-C 角色／供电和独立恢复路径；本轮没有进行这些修改。

Capture One mobile 官方将 IQ4 联机列为 Ethernet／无线。
目标是让一根 USB-C 线承载相机原有的网络协议，而非只改 USB 产品名。
原厂网络监听、Bonjour、新接口加入与 USB 所有权交接仍需单独证明。

## 复查

在装有 Capstone、Unicorn 的主机 Python 环境运行：

```sh
python3 analysis/firmware/iphone_usb_141/probe.py
```

程序只读取已固定哈希的本地原件，在主机模拟四组原厂描述符解析和一次
peripheral 角色保护，并生成证据。实体回调用接受型替身隔离类型检查；
因此测试不能证明端点绑定、USB 实际枚举、手机驱动或 Capture One 联机。
没有连接相机、加载驱动、挂载原厂镜像、执行提取的程序或刷写。
受限制的 macOS 环境可能禁止 Unicorn 的 JIT，此时应明确报告主机执行失败，
不能将其误判为相机内核错误。

原厂 RAW、Black Ref、JPEG、LUT、录像和调频生产源码均未改动。
后续先取得可验证的 USB 网络后端，再做功能菜单与测试固件；不得只加入占位开关。

## 一手资料

- [Linux 4.19 FunctionFS 描述符验证](https://github.com/torvalds/linux/blob/v4.19/drivers/usb/gadget/function/f_fs.c)：实际结果另由原厂二进制验证。
- [Apple 发布的 EEM 驱动匹配信息](https://github.com/apple-oss-distributions/AppleUSBCDCDriver/blob/main/Plists/AppleUSBCDCEEM-Info.plist)：是旧 macOS 驱动资料，不是当前 iOS 兼容性承诺。
- [Capture One mobile 支持的相机与联机方式](https://support.captureone.com/hc/en-us/articles/12628082004381-Supported-cameras-lenses-and-image-files-mobile)。
- [Apple 关于 iPhone USB-C 配件的说明](https://support.apple.com/en-us/105099)：支持 USB Ethernet 配件，不保证任意自定义 gadget 实现可用。
