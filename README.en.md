<p align="center">
  <img src="assets/readme/overview.png" width="1200" alt="IQ4 · JPEG · Color · Live View" />
</p>

# Phase One IQ4 firmware extensions

Adds in-camera JPEG output, color LUTs, film effects, composition tools and video recording to the Phase One IQ4.

Do your own research, this repo is just for study use.

Prerelease **7.6.8** displays **IQ 7.06.8 / System 9.06.8** on the camera.

[Download firmware](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.8/IQ4_7.6.8.fwp) · [Bundle and licenses](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.8/IQ4_7.6.8_bundle.zip) · [SHA256SUMS](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.8/SHA256SUMS) · [Changelog](CHANGELOG.md) · [中文](README.md)

## Antiflicker status

![50Hz / 60Hz display examples](assets/readme/antiflicker.png)

Blue identifies the XF mechanical shutter and yellow the electronic shutter; the label after SD shows the selected 50Hz or 60Hz setting. Illustrated examples above.

## Features

![JPEG output](assets/readme/features-jpeg.en.png)

![Color and film](assets/readme/features-color.en.png)

![Framing and white balance](assets/readme/features-framing.en.png)

![Capture controls](assets/readme/features-capture.en.png)

![Tethering and video](assets/readme/features-tether.en.png)

![System features](assets/readme/features-system.en.png)

## Installation

Copy the `.fwp` file to the root of an SD or XQD card and install through the camera’s native firmware update menu. Confirm **IQ 7.06.8 / System 9.06.8** afterward.

Based on **XFSystem 8.02.0 / P1Linux 6.03.21**, the package replaces only the IQ4 User application. Installing on an 8.03.3 system also replaces that system’s User application with this extension build.

## This release

7.6.8 improves SD-only and dual-card saves, card and tethered output during format changes, and recovery after an interrupted JPEG Only setting change. It also fixes preset changes in manual white balance, LUT recovery, timer cancellation and repeated Dual EXP shutter adjustments.

All 586 host scenarios passed. Physical SD and XQD cards, the camera and Capture One file saving still need validation. See the [release notes](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/tag/v7.6.8).

## Source

Extension sources are in [src](src/), and build and development tools are in [tools](tools/).

## Licenses

Third-party licenses are included in the bundle; see the [component notices](licenses/THIRD_PARTY_NOTICES.md) and [halation license notice](licenses/HALATION_NOTICE.md).

This software is based in part on the work of the Independent JPEG Group.
