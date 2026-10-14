# Stock system audio support: bounded offline review

Evidence: `system_evidence.json`, recreated by `python3 analysis/firmware/audio_probe/system_probe.py`. No target execution, device enumeration, network, calibration/security access or firmware modification. Existing exact FWR is read in memory; only small evidence is saved, no second rootfs/kernel copy.

## Conclusion

The current stock Boot does **not provide a standard ALSA PCM playback stack**. Embedded kernel config line2624 is exactly `# CONFIG_SOUND is not set`; `CONFIG_HDMI=y` does not contradict it. Therefore linking an MP3/WAV decoder into the User extension alone does not provide a known PCM output sink. This is a software-stack finding, **not proof the board is physically incapable of any audio**.

Exact source identities:

- IQ4_6.03.18.fwr: `a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300`.
- Boot_4.00.13.bin: `7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e`.
- Kernel partition starts Boot+`0x97400`,13,881,352 file bytes, SHA `b3e801100db33beeae16213f909e51c0be83b3955b56519497a36899b7feb042`. Partition record at`0x11c0` has valid0xffffffff word sum and ARM64 Image magic. The declared14,176,256-byte memory extent is deliberately not used as file length.
- Embedded kernel config gzip at Boot+`0x891de0`; exact decompressed config hash is in JSON. Banner names Linux4.19.0-p1-iq4-82477-gff46069. Live target kernel equality was not measured.

## Device trees: audio nodes exist but do not prove playback

Both original DTs have ZynqMP DisplayPort sound codec, PCM0/PCM1 and sound-card nodes plus audio DMA channels.

- DT at Boot+`0x86430`, SHA `e084f1bbe9bb3161449f68813c019c773c7a0e6862c8bc278199f12f60a80224`: parent display and DMA nodes are disabled.
- DT at Boot+`0xdd4440`, SHA `7158b89a3c1308093dcb506f5ea4f5785b8a0ac6c37e920b6e4fd0f776411b10`: display, DMA, `xlnx,dp-snd-codec`, both`xlnx,dp-snd-pcm`, and`xlnx,dp-snd-card` nodes are marked okay.

Those are SoC DisplayPort-related declarations. Kernel SOUND remains disabled; neither active Linux audio device nor a route to the camera's buzzer, a speaker DAC, or its external HDMI connector follows from those declarations. No board schematic/physical connectivity test was performed.

## Rootfs and possible custom bypass

CRC-checked134,217,728-byte ext2 rootfs, SHA `2ca2a497fb22cb3b16009f5dab2aad1f744982aaafb6c928ac688c0a3f9dbccb`, contains3,047 surveyed entries and30`.ko` modules. There are audio MIME descriptions and generic udev ALSA/sound-card rules, but no audio driver module, libasound, named common MP3/AAC/Vorbis/FLAC/Opus decoding library, aplay/amixer or common media player in this inventory. ELF files in the standard binary/library directories contain none of the six surveyed ALSA/decoder API names. These limited negatives do not exclude statically embedded or differently named private implementations.

The static `/dev` tree has no populated device entries; this is **not** runtime `/dev/snd` enumeration. Rootfs package content and current mounted filesystems are different scopes. The separate squashfs payload was not independently re-extracted in this review.

Original User contains `/dev/mem` at file offset`0x823e18` and `/dev/uio` at`0x5f0c20`; thus it can plausibly drive vendor hardware outside ALSA. It also contains IQ4Buzzer. No `/dev/iq4`, `/dev/snd` or`snd_pcm_` string is present in that exact User. These strings alone do not establish a PCM bypass; the parent's separate IQ4Buzzer call-chain review is the positive evidence for tone/duration output. A proprietary HDMI or FPGA sample FIFO remains **unproved**, not ruled out.

A normal music player therefore needs an independently verified output path, not only a UI and decoder. USB-audio or DP-audio via normal ALSA would require changes beyond this project's current User-only package and cannot be claimed available. Pitch/duration tunes through the existing buzzer are a separate, more limited behavior. No new kernel or installable package was produced.
