<p align="center">
  <img src="assets/readme/overview.png" width="1200" alt="IQ4 · JPEG · Color · Live View" />
</p>

# Phase One IQ4 firmware extensions

Adds in-camera JPEG output, color LUTs, film effects, composition tools and video recording to the Phase One IQ4.

Current version: **7.6.5**. Camera version: **IQ 7.06.5 / System 9.06.5**.

[Download firmware](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5.fwp) · [Bundle and licenses](https://github.com/William76S/phaseone-iq4-firmware-extension/releases/download/v7.6.5/IQ4_7.6.5_bundle.zip) · [Changelog](CHANGELOG.md) · [中文](../README.md)

## Antiflicker status

![50Hz / 60Hz display examples](assets/readme/antiflicker.png)

Blue identifies the XF mechanical shutter and yellow the electronic shutter; the label after SD shows the selected 50Hz or 60Hz setting. Illustrated examples above.

## Features

<table>
<tr>
<td width="50%" valign="top">

<h3>JPEG output</h3>
<p><strong>In-camera JPEG</strong><br/>
Select 4K or 24MP in Storage Setup, with JPEG quality 100. XQD offers IIQ Only, JPEG Only or IIQ+JPEG; SD follows its primary, archive or overflow policy.</p>
<p><strong>JPEG playback and deletion</strong><br/>
Supports standalone JPEG and composite playback, plus paired RAW/JPEG deletion. Paired IIQ+JPEG playback uses the RAW preview; use JPEG Only to view the JPEG effects.</p>
<p><strong>JPEG Crop</strong><br/>
Select a fixed ratio or Follow Ratio Mask for a centered crop in the photo’s orientation. RAW retains the full frame.</p>

</td>
<td width="50%" valign="top">

<h3>Color and film</h3>
<p><strong>Color LUT</strong><br/>
Place CUBE files in the SD/XQD card’s <code>LUT</code> folder and select one under Live View Settings → Color LUT. Apply to LV, JPEG or both; selection and strength persist across restart.</p>
<p><strong>Film Grain</strong><br/>
Choose strength and size under Live View Settings → Film Settings → Film Grain. Applies to JPEG, with settings retained across restart.</p>
<p><strong>JPEG Glow</strong><br/>
Choose film-red halation or colored bloom under Live View Settings → Film Settings → JPEG Glow, then adjust strength, radius and highlight threshold. Applies to JPEG, with settings retained across restart.</p>

</td>
</tr>
<tr>
<td width="50%" valign="top">

<h3>Framing and white balance</h3>
<p><strong>Manual white balance</strong><br/>
Open Manual in the white-balance settings, adjust 2500–10000 K and tint −30 to +30, then select Apply. Hold K on the main screen for quick access, or restore 5000 K and tint 0.</p>
<p><strong>Picker readout</strong><br/>
The white-balance settings show the previous picker sample’s approximate temperature, tint and source.</p>
<p><strong>Ratio Mask</strong><br/>
Tap the right-side LV icon to toggle, or hold it to select ratio and opacity; settings are saved. Ratios include XPan 65:24, 16:9, 3:2, 1:1, 5:4, 7:6, 21:9 and 17:6.</p>
<p><strong>Digital-format framing</strong><br/>
Select native, 44×33, 135 or APS-C framing in the Ratio Mask menu. Changes LV framing only and returns to native after restart.</p>
<p><strong>Perspective correction</strong><br/>
Tap the building icon on the left of LV to toggle, or hold it to set focal length. Corrects pitch in newly captured JPEGs from a 150MP setup with zero lens shift.</p>

</td>
<td width="50%" valign="top">

<h3>Capture controls</h3>
<p><strong>Delay Capture</strong><br/>
Set Off or a delay of 1–30 seconds, then select Apply. Press the shutter again during the countdown to cancel.</p>
<p><strong>External-shutter standby</strong><br/>
Choose Camera → Standby Mode → Always On for repeated technical-camera external mechanical-shutter triggering. Pauses in LV, resumes after leaving LV and returns to Original after restart.</p>
<p><strong>Dual EXP</strong><br/>
Adjust the exposure difference on the native Dual Exposure page, up to +5 EV. Use full-resolution IIQ or IIQ+JPEG.</p>
<p><strong>External Frame Averaging trigger</strong><br/>
From the native Frame Averaging page, start a sequence with Capture One’s capture command or the back’s 12-pin release cable to produce one composite IIQ.</p>
<p><strong>Two-shot overlay</strong><br/>
Use the first shot as an LV composition reference and complete the overlay with the second. With JPEG output selected, save a 4K or 24MP composite using the second shot’s crop setting.</p>

</td>
</tr>
<tr>
<td width="50%" valign="top">

<h3>Tethering and video</h3>
<p><strong>Tethered JPEG</strong><br/>
Provides USB output for ordinary newly captured 4K/24MP JPEGs. Use an empty Capture One naming template to retain JPEG filename extensions.</p>
<p><strong>Video</strong><br/>
Select the LV video icon, then use the shutter to start or stop. Records silent H.264/MP4 at 764p or 480p, with XQD as the default destination.</p>

</td>
<td width="50%" valign="top">

<h3>System features</h3>
<p><strong>Dynamic CPU frequency</strong><br/>
Enable in System Settings to lower CPU frequency when idle and restore performance before work. The selection persists across restart.</p>
<p><strong>Melody playback</strong><br/>
System Settings provides play and stop controls for three monophonic melodies.</p>
<p><strong>Localization and capacity</strong><br/>
Added menus follow the camera language, and remaining-shot estimates account for output format and JPEG size.</p>

</td>
</tr>
</table>

## Installation

Copy the `.fwp` file to the root of an SD or XQD card and install through the camera’s native firmware update menu. Confirm **IQ 7.06.5 / System 9.06.5** afterward.

Based on **XFSystem 8.02.0 / P1Linux 6.03.21**, the package replaces only the IQ4 User application. Installing on an 8.03.3 system also replaces that system’s User application with this extension build.

## This release

7.6.5 fixes JPEG saving stopping after transient lock contention during capture bursts, retaining completed results while finalization continues. See the [release notes](RELEASE7.6.5.md).

## Development

Building requires Python 3.12+ and a legally obtained stock 8.02.0 package; see the [build guide](../BUILD.md). Start with the [developer guide](AGENT_START_HERE.md) for code structure and feature integration.

## Licenses

Third-party licenses are included in the bundle; see the [component notices](../deploy/iq4_7.6.5/THIRD_PARTY_NOTICES.md) and [halation license notice](../deploy/iq4_7.6.5/HALATION_NOTICE.md); project-owned source has no separate open-source license grant.

This software is based in part on the work of the Independent JPEG Group.
