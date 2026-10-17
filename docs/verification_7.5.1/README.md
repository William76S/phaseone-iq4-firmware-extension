# Host verification for IQ4 7.5.1

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## 本次变更验证

## 7.5.1 · 2026-10-17：单SD JPEG任务与菜单精简

单SD／XQD不可用时，原厂SD RAW发布分支不会设置JPEG pending，而扩展照片记录已入队，造成只有IIQ且尺寸设置持续忙碌。现由已有JPEG worker在确认普通新拍SD RAW已发布且身份匹配后补入原厂JPEG队列；一次性安排，锁忙重试，JPEG Only等待准确RAW文件关闭。4K/24MP共享修复，XQD与双RAW目的地保留原触发。

移除JPEG耗时／质量／状态，以及透视校正预览状态／上张JPEG；质量仍100。补查单SD全部原厂模式选择自动回到Primary；菜单仍列出原厂项目，没有新增灰显。保留7.5动态调频，RAW/Black Ref/校准像素处理未改。

新增单SD收据用例在正式jpeg-only-retirement组；SD保存/资源归还在jpeg-worker组；Primary策略覆盖无XQD时五种其它选择归一。菜单用例验证移除调试行后尺寸、裁切与中英文交互。61项工具检查通过。原厂分支的精确地址/字节见[静态记录](../../analysis/firmware/sd_jpeg_118/NATIVE_RESULT.json)。未执行相机验收；Unicorn退出132，不计为执行通过。
