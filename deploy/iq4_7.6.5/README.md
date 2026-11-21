# IQ4 7.6.5 测试固件

2026-11-04；P1Linux/IQ7.06.5、System9.06.5。

修复连续JPEG保存中收据锁短暂繁忙被当作永久Hold的问题。保留精确照片记录并由原worker延期收尾，不重复写入JPEG、不重复清理RAW。效果、RAW、Black Ref及既有保护保持。

通过210对象双构建、87组387次主机用例及61项工具检查；实机验收待完成。优先验证单XQD、24MP、IIQ+JPEG与LUT/光晕/颗粒同时开启的连续拍摄及正常关机。

沿用既有FWP更新方式，仅更新Linux User应用。正常启动下可回装既有版本；未验证应用启动失败后的独立恢复。第三方许可随包保留。

文件：IQ4_7.6.5.fwp，15,243,596字节。
SHA256：`5580dd6289048e0048a94a744315a84f50b5473305f1849be92db0e6b4e450d7`。

[版本说明](https://github.com/William76S/phaseone-iq4-firmware-extension/blob/v7.6.5/docs/RELEASE7.6.5.md) · [验证](https://github.com/William76S/phaseone-iq4-firmware-extension/blob/v7.6.5/docs/verification_7.6.5/README.md) · [完整更新日志](https://github.com/William76S/phaseone-iq4-firmware-extension/blob/v7.6.5/docs/CHANGELOG.md)
