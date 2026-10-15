# IQ4 7.1.13 验证记录

日期2026-10-15，P1Linux/IQ7.01.13、System9.01.13。本版改用原厂按钮底图完成后的绘制层门控：有效Always On下保留170px主快门圆圈，跳过独立小快门图标与两条文字路径。普通／长曝光按钮overlay也隐藏；Black Ref、Original、真实Delay与LV暂停仍原厂显示。控件和采集状态不写入。7.1.12后续用户反馈未解决，旧记录保留。

- 两个独立生成目录，从同一源码根完整编译192对象，逐对象、User、FWP一致。
- 145 hooks、1478原厂窗口检查通过；两个旧formatter现场已恢复原指令。
- 53组正式主机检查及61项构建工具检查通过。
- [原厂构造与绘制](../../analysis/firmware/standby_draw_106/NATIVE_DRAW_EVIDENCE.json)和[生产ARM门控与桥接](../../analysis/firmware/standby_draw_106/PRODUCTION_DRAW_EVIDENCE.json)：30绘制病例、2桥接ABI病例。模式、读取、状态及图形服务为明确替身；没有实际屏幕和机械快门输入。

FWP 14848259 bytes，SHA `6b049f678c1272dfc3aa9cb3eb3feeb28c4e7a4ead88081ab6207a0075f7fe13`。User SHA `57b5d721dfe335659d41e85372d8356cf52b107e788ee13059badc490f5de254`。完整身份见[最终核验](FINAL_VERIFICATION.json)，源和主机结果绑定保留。

没有连接相机、安装固件或验收拍摄。不是独立克隆复现，也没有证明User无法启动时的独立恢复。100px小按钮共享底图的实际像素尚未核验；本次主界面显示、机械同步、Original和关机效果由用户刷卡确认。
