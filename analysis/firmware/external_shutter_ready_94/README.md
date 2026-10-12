# IQ4 第三方机械快门持续待命：第一轮研究

2026-10-12。当前固件仍为7.0.25；本轮仅只读分析，没有新增开关、构建新固件、连接相机或修改相机状态。

目标是在第三方机械快门和一根PC-sync线下，减少每次拍摄前手动唤醒的步骤。必须分别确认后背上电、传感器准备、同步触发准入，以及本次曝光结束后的资源归还。保持处理器或屏幕不休眠不等于持续接收有效曝光同步。

## 原厂公开工作流

IQ3时期的原厂说明提供Normal和Zero Latency；Zero可在第一次镜头释放时同步，一根同步线即可，代价是覆盖部分电源管理、增加耗电。旧手册也说明保持传感器唤醒可能增加温度和噪声；这些描述不能替代IQ4的实测。

IQ4原厂机械快门流程要求Electronic Shutter关闭，先在后背按Capture或按唤醒线按钮，再释放镜头机械快门。过久未释放时，原厂会放弃本次准备并提示。原厂文档不提供IQ4的Zero Latency菜单。

- [旧IQ系列工作流](https://www.phaseone.com/wp-content/uploads/2021/12/Manual_Phase_One_XF_Web.pdf)
- [IQ4技术相机工作流](https://www.phaseone.com/wp-content/uploads/2022/01/XT_Manual_Book_IQ4_2022_Interactive.pdf)

## 本轮查到的代码

- [传感器准备与捕获等待](SENSOR_READY.md)：真实Sleep切换、CaptureManager的准备／延迟掉电，以及同步等待结构。存在电源保持后端，但没有证明仅保持上电即可实现单线连续拍摄。
- [BlackControl与低延迟文案](BLACK_CONTROL.md)：BlackControl由原厂黑参考配置派生，不能固定它来冒充独立零延迟设置。Prepare Low Latency Capture目前只确证语言表项，没有完成持续待命后端的接线证据。

所有静态窗口绑定精确P1Linux6.03.21 User哈希；原件不分发。原厂指令地址只说明对应版本，不能套到其他版本或传感器。

## 可行性与下一步

软件实现持续待命值得继续研究，当前已有原厂电源／准备调度可追；尚未证明完整同步握手与退出行为，不能宣称已恢复IQ3 Zero Latency，也不能把取消一个超时判断当成实现。

接入前应证明：镜头同步信号准确开始本次采样；等待期间不会把传感器积分／旧采样当成新曝光；完成原厂读出、RAW/JPEG、Black Ref后才重新准备；取消、拔线、卡忙、温度保护、退出和关机均能结束等待。同步等待的event与force-stop integration event需要按各自对象追踪，不混为同一个超时。

产品入口适合一个默认关闭的“外部快门持续待命 / External Shutter Ready”开关，限第三方机械快门且ES关闭。当前只是设计方向；没有实际菜单或持久配置。正常关闭应归还原厂准备状态和电源管理，不更改Black Ref设置或底层寄存器常量。
