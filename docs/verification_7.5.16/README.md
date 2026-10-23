# 7.5.16 验证

207对象开发构建与默认复建逐对象、User及FWP一致；只有菜单、本地化、LUT核心和导入四个对象变化。179 hooks、1656原件窗口验证通过。

- CURRENT_HOST_TESTS.json：73组、308次正式主机场景。
- LUT_SANITIZERS.json：LUT核心和导入的ASan/UBSan。
- LUT_NATIVE_MENU.json：原厂菜单可见性、计数和选择准入的5个窗口。
- LUT_LIBRARY_EVIDENCE.json：功能范围、来源和交付身份。
- JPEG_PERFORMANCE_REVIEW.json：静态性能检查和历史计时的边界。

没有连接、刷写或实测相机。主机子进程启动用于验证新进程恢复，不是相机重启验收。当前没有新的JPEG速度或开机耗时测量。
