# 联机空闲与动态调频

本记录核查仅USB联机是否持续占用原厂Working资源。原件固定为发布清单要求的P1Linux 6.03.21，扫描50处资源客户端注册调用，并检查USB连接管理器参数来源、连接循环和IQP Ping处理。相关虚调用对象为四个USB布尔属性，不是Working资源客户端。

结果支持单纯保持USB连接可以进入现有空闲策略，不需要加入“断线才可降频”条件。实际LV、拍摄、传输、CPU／I/O工作和未知资源仍由各自准入检查保护。本记录没有当前Capture One网络追踪、设备频率驻留或功耗测量，也不能证明任意主机请求都没有工作负载。

运行 `build/native-audit-env/bin/python analysis/firmware/passive_tether_119/audit.py` 重做离线检查，需要本地原厂输入及Capstone。输出[EVIDENCE.json](EVIDENCE.json)，不连接相机。
