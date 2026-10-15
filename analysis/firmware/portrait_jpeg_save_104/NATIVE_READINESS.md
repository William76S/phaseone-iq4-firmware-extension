# Portrait JPEG rotation readiness

This is an offline audit of the exact stock P1Linux 6.03.21 application. It
does not access a camera, storage card, private photograph or SDK. The stock
SHA-256 is `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

The previously added portrait tests initialized the capture node's rotation
before calling the extension's capture-admission hook. The original firmware
does not guarantee that order. The new executable checker establishes a
specific lifecycle defect in the extension's early rotation snapshot.

## A capture node's image fields are populated later

The original Capture Node constructor at `0x8c21ac` initializes the event
parent, ownership slots, invalid catalog index and node ID. It does not write
the image width at `+0x38`, height at `+0x3c`, or rotation at `+0x70`. The
checker executes the original constructor and its original parent functions
until its first allocation. Six canary cases confirm that an old rotation
survives that initialization, including a value which is not a legal angle.

The original `0x79d300` hands this node to the input queue through
`0x8c58e8`. RAW processing subsequently hands the same node to the catalog
queue at `0x7b95ac`, through `0x8c5920`. The catalog consumer `0x492598`
pops that queue and extracts the node from the queue entry's `+8` member.
Only this later consumer populates the node's image fields:

- `0x492868..0x492880` copies completed metadata `+0x68/+0x6c` to node
  `+0x38/+0x3c`.
- `0x4928b8..0x4928c0` copies completed metadata `+0x18` to node `+0x70`.
- `0x4950ac` returns the metadata wrapper's `+0x40` payload pointer,
  matching the exact pointer identity already used by RAW receipts.
- `0x48c88c..0x48c894` reads node `+0x70` as a signed integer and converts
  it to the renderer's float angle. These are integer degrees, not radians,
  a float bit pattern or an EXIF orientation enum.

The native executable cases show that an earlier node value of 0 can become
90, 90 can become 0, and an unsupported old value can become a legal 270.
Freezing the old field at input-queue admission then comparing it with the
renderer-ready field can reject an otherwise valid photograph. These cases
are exact native lifecycle counterexamples, not proof that a particular
camera's red-light hang followed this path.

## The catalog mutex provides a completion boundary

The consumer acquires `catalog + 0x1c0` at `0x492654..0x492660`. It installs
the same node in catalog slot `+0x20` at `0x4926c0`, before publishing the
image fields, but still holds that mutex. It writes the geometry and angle,
notifies IFM's index property at `0x4929cc`, and releases the mutex at
`0x4929d4`. At `0x4929ec`, it additionally passes the initialized node to
`0x8c5958`, which queues its entry in capture pool `+0x1b8`.

The extension's `catalog_photo` uses `CatalogLock(cat + 0x1c0)` before
checking slot, index, node and name. A successful exact-identity catalog
callback therefore cannot observe the earlier half-populated catalog slot.
This is the appropriate boundary for the card receipt to freeze the native
pixel rotation once. Retrying a JPEG job must preserve that frozen value.
The optical pitch, lens settings and feature selection still belong to the
original capture-admission snapshot; they must not be read from the live UI.

The same native initialization precedes the ready-node storage handoff.
The tether adapter should likewise consume the initialized photograph's
native pixel rotation under its existing exact node and metadata ownership
checks, rather than reusing the old admission-time node field. A physical
roll-derived orientation is not interchangeable with the selected native
pixel rotation; user rotation preferences may affect that contract.

## Verification and limits

Run:

```sh
build/native-audit-env/bin/python \
  analysis/firmware/portrait_jpeg_save_104/check_native_rotation_readiness.py \
  --output analysis/firmware/portrait_jpeg_save_104/NATIVE_ROTATION_READINESS.json
```

The record binds 28 exact original instructions, six native constructor and
late-publication cases, and four native completed-RGB argument cases. The
last cases execute `0x8e1b40..0x8e1b78` and confirm that both 4K and 24MP
portrait dimensions and their actual pixel pointer are forwarded unchanged
to the JPEG encoder. They do not execute the real pixel renderer or codec.

The audit does not establish when metadata `+0x18` first becomes ready
before the input queue. It therefore does not propose replacing one early
unproved read with another. It does not change RAW metadata, orientation,
pixels, Black Ref, card ownership or camera state, and does not establish
device acceptance of the repair. The JSON supplies five small original pin
windows for an implementation which consumes the later native boundary.
