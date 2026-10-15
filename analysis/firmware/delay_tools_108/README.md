# 原厂工具倒计时的端到端 ARM 检查

运行 `build/native-audit-env/bin/python analysis/firmware/delay_tools_108/check_production_chain.py`。脚本新编译生产 UI、取消和桥接源码，重新生成 `PRODUCTION_CHAIN_EVIDENCE.json`；不访问相机。

与 107 的绘制检查相比，此处不再替代后端票据查询。从原厂 `8f7d68` 路由执行扩展的真实计时准入、票据发布和查询，再执行原厂圆钮绘制。两工具覆盖 3 秒、2 秒、取消、旧事件、重新开始及原厂到期提交命令。帧平均的原厂判断分支确认首帧等待时 Start 仍可见、进度面板隐藏；原 Stop hook 通过真实已链接 pin 校验，向准确的原 Abort 发送一次通知。

另执行原厂 `415354`／`414a60` 的实际派生构造指令，不手填 Bool／UInt 的虚表和初始值。Bool 的 `+8` 是 `9f1988`，UInt 的 `+8` 是 `9f1cf8`。旧 Bool 守卫误写成 `9f1920`，导致真实票据已有 3000ms、圆钮仍画原数值；复现保存于 `BOOL_GUARD_FAILURE.json`。早期手填虚表的 108 通过结果不构成身份验证，已由真实构造复现及修复后报告取代。

基类 OS 事件／锁构造、TLS／队列投递、计时服务、图形输出及通用面板显隐是明确的模拟边界。原厂派生构造赋值／初始化、UInt／Bool getter、setter、通知调用和 UI observer／dirty 指令参与执行，但不模拟传感器、FA 恢复完成、RAW 完成或屏幕像素；结果不代表实机验收。
