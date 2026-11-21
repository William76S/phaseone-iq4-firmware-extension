<p align="center">
  <img src="docs/assets/readme/overview.png" width="1200" alt="IQ4 · JPEG · Color · Live View" />
</p>

# Phase One IQ4 功能扩展

为 Phase One IQ4 增加机内 JPEG、色彩 LUT、胶片效果、构图工具和录像等功能。

当前版本 **7.6.5**，机内版本为 **IQ 7.06.5 / System 9.06.5**。

[下载固件](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5.fwp) · [完整包与许可](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5_bundle.zip) · [更新日志](docs/CHANGELOG.md) · [English](docs/README.en.md)

## 防闪烁状态

![50Hz / 60Hz 显示示意](docs/assets/readme/antiflicker.png)

蓝色表示 XF 机械快门，黄色表示电子快门；频率显示在 SD 图标后，只显示当前选定的 50Hz 或 60Hz。上图为显示示意。

## 功能

<table>
<tr>
<td width="50%" valign="top">

<h3>JPEG 输出</h3>
<p><strong>机内 JPEG</strong><br/>
在存储设置中选择 4K 或 2400 万像素，JPEG 质量为 100。XQD 可选仅 IIQ、仅 JPEG 或 IIQ+JPEG，SD 按主存储、归档或溢出策略保存。</p>
<p><strong>JPEG 回放与删除</strong><br/>
支持独立 JPEG 和合成图回放，以及同名 RAW/JPEG 配对删除。IIQ+JPEG 的配对回放使用 RAW 预览，查看 JPEG 效果可使用 JPEG Only。</p>
<p><strong>JPEG 裁切</strong><br/>
选择固定比例或“跟随比例遮罩”，按照片方向居中裁切。RAW 保留完整画面。</p>

</td>
<td width="50%" valign="top">

<h3>色彩与胶片</h3>
<p><strong>色彩 LUT</strong><br/>
将 CUBE 文件放入 SD/XQD 卡的 <code>LUT</code> 文件夹，在“实时取景设置 → 色彩 LUT”选择。可应用于 LV、JPEG 或两者，选择与强度重启后保留。</p>
<p><strong>胶片颗粒</strong><br/>
在“实时取景设置 → 胶片设定 → 胶片颗粒”选择强度和粗细。应用于 JPEG，设置重启后保留。</p>
<p><strong>JPEG 光晕</strong><br/>
在“实时取景设置 → 胶片设定 → JPEG 光晕”选择胶片红晕或彩色柔光，调整强度、范围和高光起点。应用于 JPEG，设置重启后保留。</p>

</td>
</tr>
<tr>
<td width="50%" valign="top">

<h3>取景与白平衡</h3>
<p><strong>手动白平衡</strong><br/>
在白平衡设置中进入“手动”，调整 2500–10000 K 色温和 −30 至 +30 色调，点“应用”生效。主界面长按 K 可快捷进入，也可恢复为 5000 K、色调 0。</p>
<p><strong>吸管读数</strong><br/>
白平衡设置可查看上一次吸管取样的近似色温、色调和来源。</p>
<p><strong>比例遮罩</strong><br/>
LV 右侧图标短按开关、长按设置比例与透明度，设置自动保存。支持 XPan 65:24、16:9、3:2、1:1、5:4、7:6、21:9 和 17:6。</p>
<p><strong>数码变焦取景</strong><br/>
在比例遮罩菜单中选择原生、44×33、135 或 APS-C 画幅。只改变 LV 取景，重启恢复原生画幅。</p>
<p><strong>透视校正</strong><br/>
LV 左侧建筑图标短按开关、长按设置焦距。用于 150MP、零移轴时新拍 JPEG 的俯仰校正。</p>

</td>
<td width="50%" valign="top">

<h3>拍摄控制</h3>
<p><strong>延迟拍摄</strong><br/>
设置关闭或 1–30 秒延迟，点“应用”生效。倒计时中再次按快门可取消。</p>
<p><strong>外接快门待命</strong><br/>
在“Camera → Standby Mode”选择“Always On”，用于技术相机的外接机械快门连续触发。进入 LV 暂停，退出 LV 后恢复，重启回到 Original。</p>
<p><strong>Dual EXP</strong><br/>
在原厂双曝光页面调节曝光差，最高 +5 EV。使用全尺寸 IIQ 或 IIQ+JPEG。</p>
<p><strong>帧平均外部触发</strong><br/>
在原厂帧平均页面，通过 Capture One 拍摄命令或后背 12-pin 快门线启动序列，输出一张合成 IIQ。</p>
<p><strong>两张叠加</strong><br/>
第一张作为 LV 构图参考，第二张完成叠加。选择 JPEG 输出后，可保存 4K 或 24MP 合成图，裁切比例跟随第二张设置。</p>

</td>
</tr>
<tr>
<td width="50%" valign="top">

<h3>联机与录像</h3>
<p><strong>JPEG 联机</strong><br/>
提供普通新拍 4K/24MP JPEG 的 USB 联机输出。Capture One 使用空命名模板，以保留 JPEG 文件后缀。</p>
<p><strong>录像</strong><br/>
点击 LV 录像图标进入录像模式，用快门开始或停止。默认保存到 XQD，格式为无音轨 H.264/MP4，可选 764p 或 480p。</p>

</td>
<td width="50%" valign="top">

<h3>系统功能</h3>
<p><strong>动态调频</strong><br/>
在系统设置中开启，空闲时降低 CPU 频率、工作前恢复性能。开关选择重启后保留。</p>
<p><strong>旋律试播</strong><br/>
系统设置提供三首单音旋律的播放和停止控制。</p>
<p><strong>中文与容量估算</strong><br/>
新增菜单跟随系统语言，剩余张数结合输出格式和 JPEG 尺寸估算。</p>

</td>
</tr>
</table>

## 安装

将 `.fwp` 文件放到 SD 或 XQD 卡根目录，通过相机原厂固件更新菜单安装。完成后核对 **IQ 7.06.5 / System 9.06.5**。

扩展基于 **XFSystem 8.02.0 / P1Linux 6.03.21**，仅替换 IQ4 的 User 应用。安装到 8.03.3 系统时，其 User 应用同样会被本扩展版本替换。

## 本版更新

7.6.5 修复连续拍摄时 JPEG 保存因短暂锁竞争而停止的问题，保留已完成结果并继续收尾。详情见[版本说明](docs/RELEASE7.6.5.md)。

## 开发

构建需要 Python 3.12+ 和合法取得的原厂 8.02.0 安装包，步骤见[构建指南](BUILD.md)。代码结构与接入方式见[开发入口](docs/AGENT_START_HERE.md)。

## 许可

第三方许可随完整包提供，详见[组件说明](deploy/iq4_7.6.5/THIRD_PARTY_NOTICES.md)与[光晕模块许可](deploy/iq4_7.6.5/HALATION_NOTICE.md)；项目自有源码未单独授予开源许可。

This software is based in part on the work of the Independent JPEG Group.
