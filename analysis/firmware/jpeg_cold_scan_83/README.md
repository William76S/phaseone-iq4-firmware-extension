# JPEG 冷启动回放重建

本模块复核并修复了 7.0.10 的 JPEG Only／叠加合成 JPEG 在重启后无法进入回放图库的问题。照片文件没有丢失；扩展的启动扫描没有枚举到它们。以下是静态和主机证据，当前版本尚未在相机上验收。

## 原因与修复

原厂 `0x826010` 并不是支持通配符的 FindFirst：它经 `0x8264f8` 解析**原样路径**，先调用 `__xstat`，再调用 `opendir` 和一次 FindNext。旧扩展把当前目录拼为 `DCIM/<folder>/*.*`，原厂会把星号当文件名的一部分；不存在这个路径时，扫描返回空。原厂自身 `0x493598` 只用 `%s` 格式传当前目录。

修复后传入原厂当前目录，逐项枚举真实名称。原厂 `opendir` 失败后也可能返回 FindFirst=1，因此必须验证真实 `FileInfo+0x140` 搜索句柄；失败时关闭搜索、退还卡租用并保留重试请求，不把失败当空图库。目录身份只比较有效 C 字符串和终止 NUL，不再要求其后 220 字节的无关内存稳定。

仍沿用现有 JPEG worker 的空闲等待，不新增线程、不阻塞卡通知。一次最多登记 4 个候选，目录名列表最多 1024 个；仅扫描当前原厂选择的 DCIM 文件夹。RAW+JPEG 保留原厂 RAW 记录，不追加重复 JPEG；普通 JPEG Only 和 `DExxxxxx.JPG` 才进入真实 JPEG 解码／回放路径。卡缺失、忙卡、目录变化、坏 JPEG、未知解码结果、所有权清理和本次发布失败规则保留。

## 可复核证据

- `inspect_native.py`：标准库 Python，绑定原厂 User SHA-256，验证 8 个指令窗口、6 个调用目标和 4 个真实 PLT 动态符号身份（`__xstat`、`opendir`、`readdir`、`closedir`），核对 FileInfo 字段及原厂目录格式。
- `NATIVE_DIRECTORY_ABI.json`：上述有限静态审核结果。
- `HOST_NEGATIVE_REGRESSION.json`：使用同一新测试和**未修改的 7.0.10 冷扫描源码**，旧实现确定性失败；修复后通过 34 个场景。临时源码、编译和目录已清理。
- `tools/firmware/stock_jpeg_gallery_55/test_cold_scan.cpp`：用私有临时目录实际执行 `stat`／`opendir`／`readdir`，验证含 JPEG 的目录仍不能通过字面 `/*.*` 访问。另覆盖非零状态但无搜索句柄、句柄关闭、仅 strlen+1 长度的目录缓冲、NUL 后变化、原厂合同 pin 不符、去重和 RAW／Black Ref 不修改。

复核命令：

```sh
python3 analysis/firmware/jpeg_cold_scan_83/inspect_native.py
python3 tests/run_current.py
```

主机测试中的 native catalog、JPEG 元数据探测和卡租用仍是明确的模拟接口；真实临时目录测试不能替代相机冷启动、图库、存储卡移除或恢复验收。
