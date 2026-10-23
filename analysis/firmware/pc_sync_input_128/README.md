# IQ4 rear PC-sync socket: deeper input-path survey

2026-10-22. Read-only offline inspection of the exact original IQ4 User and Boot. Production remains7.5.10; no camera was connected, no port was driven or shorted, and no firmware was built or installed. This follows the user's request to check whether ALPA PC output could reach the IQ4 rear PC socket as a capture input while the sensor is already prepared.

**Result: no software-identifiable rear-PC input/status/direction path was found in the inspected original interfaces. A firmware-only implementation remains unproven. This is not a measurement of the connector circuit and does not establish that a physical sensing route is impossible.**

## New evidence beyond the earlier application review

[probe.py](probe.py) checks the pinned originals, then records [EVIDENCE.json](EVIDENCE.json):

- Three contiguous register-field arrays were inspected, containing242,248 and474 named32-byte records. The flash bank provides six FLASH_TRIG fields: delay, delay unit, arm, manual release, disable-XTrig and enable. No identified PC/flash external-input/status/direction field appears in these arrays. LED_FLASH fields are recorded separately and are not relabelled as the rear PC connector.
- MultiConn has separately named status, interrupt and interrupt-mask fields. These positively establish an existing external-input software interface. Other-bank USE_LEMO selector names do not by themselves assign an IQ4 rear connector or prove electrical interchangeability.
- The ordinary IQ4GpioPinConfiguration constructor's direct argument literals were decoded:19 MIO,29 register-backed and7 PCAL6408A objects. Generic GPIO objects have reads, but no physical PC-socket net assignment was recovered. The MIO initializer skips one mode and mode dispatch uses fixed branches; that alone is not enough to label a pin an input or a free PC-sensing GPIO.
- Both stock device trees were inspected for GPIO, UIO, FPGA and pin-control bindings. They contain general SoC GPIO/UIO paths but no identified PC/flash-sync input binding or GPIO line name. Static device trees do not show every runtime state, private MMIO route or PCB net.
- All2156 regular rootfs files were surveyed for selected PC/flash/XTrig/sysfs GPIO/MMIO literals. The selected hits are generic MMIO tools and PL scripts, rather than an identified rear-PC input service. Absence of those literal names does not exclude indirect or unnamed access.
- The exact three PL payloads and Igloo component identities were recorded. No RTL, synthesis pin constraints or board netlist was recovered. Their presence does not reconstruct the physical path between the connector, protection/driver circuitry and a fabric pad.

The selected original windows and checked instructions are hash-bound. Argument extraction is static, **not execution of the GPIO constructor or hardware**. No full device tree, kernel, FPGA payload or original application is published by this survey.

## Meaning for PC-to-PC capture

ALPA's manufacturer manual describes the12 FPS PC connector as an alternative digital-back sync output and provides SETSYNCHBOTH for the PC and LEMO outputs. That supports investigating the source end, subject to the actual chosen sync program. Godox's documented IN/OUT setting proves that device has those modes; it does not prove an IQ4 PC socket has the same electrical design.

Phase One's documented IQ4 mechanical-sync route is lens PC → IQ4 Multiport; the back's PC socket is used to trigger the flash. Existing prepared-sensor logic removes a preparation step, but it cannot make an electrically unobserved contact closure visible to software. A useful capture input must also preserve the exposure/trigger timing contract; synthesising a late screen-shutter request is not a proven equivalent.

The next missing evidence is **board-level electrical connectivity**: a schematic, authoritative pin/circuit specification or properly identified PCB traces showing whether the PC centre contact reaches any input/feedback path. A generic GPIO direction bit or a readable output register does not answer that. If such a path exists, its polarity, permitted electrical levels and connection to the capture timing logic still need establishing. If the socket is output-only after its interface circuitry, an application or kernel switch alone cannot supply the missing input circuit.

No arbitrary GPIO-direction change, output-to-output cable trial, injected voltage or blind input-mode firmware follows from these results. The known Multiport capture route remains the supported development path until the physical question is resolved.

## Sources and reproduction

- [Prior bounded PC-output/input inspection](../low_latency_preparation_96/PC_PORT_INPUT_REVIEW.md).
- [Original MultiConn and LV/capture separation](../low_latency_preparation_96/IQ4_LV_EXTERNAL_SYNC_REVIEW.md).
- [Phase One IQ4 manual, page99](https://www.phaseone.com/wp-content/uploads/2022/01/XF_Manual_Book_IQ4_2022_Interactive.pdf).
- [ALPA-authored12 FPS manual, release3.00, pages5 and29](https://www.profotshop.ch/shop/resources/downloads/ALPA_FPS_Manual_300.pdf). This older manual establishes the described interface design, not current IQ4 compatibility or the user's sync-program selection.
- [Godox X2T-O manual, sync socket settings](https://www.godox.com/Downloads/Godox_X2TO.pdf).

```sh
build/native-audit-env/bin/python analysis/firmware/pc_sync_input_128/probe.py
```

No production code, build manifest, release identity or installed camera setting changes. The withdrawn XQD startup optimisation is unrelated and remains removed.
