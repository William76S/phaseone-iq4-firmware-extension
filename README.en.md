<p align="center">
  <img src="assets/readme/overview.png" width="1200" alt="IQ4 · JPEG · Color · Live View" />
</p>

# Phase One IQ4 firmware extensions

Adds in-camera JPEG output, color LUTs, film effects, composition tools and video recording to the Phase One IQ4.

Current version: **7.6.6**. Camera version: **IQ 7.06.6 / System 9.06.6**.

[Download firmware](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.6/IQ4_7.6.6.fwp) · [Bundle and licenses](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.6/IQ4_7.6.6_bundle.zip) · [Changelog](CHANGELOG.md) · [中文](README.md)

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

Copy the `.fwp` file to the root of an SD or XQD card and install through the camera’s native firmware update menu. Confirm **IQ 7.06.6 / System 9.06.6** afterward.

Based on **XFSystem 8.02.0 / P1Linux 6.03.21**, the package replaces only the IQ4 User application. Installing on an 8.03.3 system also replaces that system’s User application with this extension build.

## This release

7.6.6 preserves JPEG render retries during receipt-lock contention and retries failed SD-only wake notifications.

This is a prerelease; camera validation is pending. A separate known issue remains: initial receipt-admission contention can save RAW without scheduling its JPEG. See the [release notes](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/tag/v7.6.6).

## Source

Extension sources are in [src](src/), and build and development tools are in [tools](tools/).

## Licenses

Third-party licenses are included in the bundle; see the [component notices](licenses/THIRD_PARTY_NOTICES.md) and [halation license notice](licenses/HALATION_NOTICE.md); project-owned source has no separate open-source license grant.

This software is based in part on the work of the Independent JPEG Group.
