# LV 录像

本版录像使用原厂未合成的 LV 帧、OpenH264 软件编码和 MP4 封装。默认写入 XQD，无音轨。可选择 764p 或 480p；较高档请求 1024×768，并接受原厂实际返回的 1024×764/768，480p 为 640×480。使用实际帧尺寸，不放大成 1080p。

LV 右侧录像图标短按切换录像模式，开启时显示蓝点；长按进入状态与设置。开启后由屏幕快门或已支持的实体快门开始录制，再按一次停止并收尾。录制显示红框，停止后消失。录像源不含显示用的比例遮罩或叠加预览。

编码设置为 H.264 Baseline，目标 24 Mbps，按可用 CPU 选择线程与 slice 数。MP4 使用真实帧时间间隔；编码器的 30 fps 参数不是实际新帧率保证。照片 JPEG 的质量 100 与 H.264 码率是不同参数。当前没有 1080p60 或硬件视频编码实现。

生产源码入口：

- `tools/firmware/f4_video_clean_77/`：帧消费、分辨率请求、编码、会话与控制。
- `tools/firmware/display_pin_compat_77/video_quick.cpp`、`border.c`：图标和录制红框。
- `tools/firmware/f4_shutter_control_64/`：快门事件。
- `tools/firmware/f4_h264_mp4_67/`、`f4_mp4_duration_68/`：编码包与 MP4 时间轴、文件收尾。
- `tools/firmware/f4_card_acquire_64/`、`f3_stream_transaction_02/`：原厂存储卡申请与文件事务。

`native_mkv.h` 的名称来自早期容器接口。当前 MP4 模块复用其中的写入、状态与时间结构；保留此头文件不表示本版输出 MKV，也不开放早期 AVI/MJPEG 原型。

完整源码构建见项目根目录 `BUILD.md` 与 `tools/repro/recipes.json`。模拟帧、主机文件事务和 MP4 时间轴测试不能替代相机帧率、长时间录制、满卡或断电验收；本版的验证范围见 `docs/RELEASE_7.0.md`。
