# Capture One renames an IQP JPEG as IIQ

Read-only audit of installed Capture One **16.7.7.19**, following the 7.0.28
IIQ+JPEG hardware result reported on 2026-10-13. No application was launched or
modified, and no camera or SDK session was created for this audit. Addresses are
arm64 Mach-O virtual addresses. No vendor binaries, photos or full logs are
included. [Input and code-window hashes](CAPTURE_ONE_EXTENSION_CHECK.json) bind
the following findings.

## Result

The supplied JPEG filename and extension reach Capture One correctly. The main
application then replaces the extension with its Phase One capture naming
preference: **`tif` or `iiq` only**. This occurs above the CaptureCore receive and
save layer inspected in [the earlier audit](CAPTURE_ONE_HOST_COMPATIBILITY.md).
That earlier audit explicitly left application import unverified; the observed
7.0.28 test now demonstrates failure in that higher layer.

Changing the normal IQP filename, image extension property, Exif, manufacturer or
camera model cannot bypass this particular extension override. Its Phase One
test uses a provider identity created by the host library, rather than a field
from the individual camera or image. This conclusion is specific to the
inspected receive/naming path and version; it is not a claim that every possible
Capture One workflow or future host version is incapable of JPEG import.

## Observed failure chain

The existing host logs show, at 02:56:50.983 on 2026-10-13:

- IQP delivery with a `.JPG` filename and size **1,744,167 bytes** (anonymized
  filename example: `CAM00001.JPG`).
- Received image property `0x012F00BE`, **Default filename extension**, value
  `JPG`. The preceding RAW object's value was `IIQ`.
- Two caught RAW-parser “Unsupported image file format” messages, consistent
  with the previous Finalize analysis; the JPEG still reaches the image queue.
- The application later reports “Could not insert image for captured path” for
  a final basename ending ` 1.iiq` at 02:56:59.634 (anonymized example:
  `Capture00001 1.iiq`).

The parent task inspected the actual output: the original RAW is 119,842,318
bytes with a TIFF header; the second `.iiq` contains a valid **3840 × 2880 JPEG**,
SOI/EOI intact, SHA-256
`9e08e53716a89660803da995b34193b1e92995c7c6bdf7bd0006a650f54b8a3b`.
It made a separate `.JPG` copy without modifying that original. This audit did
not itself validate catalog insertion or display of the renamed copy.

## Main application: unconditional provider-specific extension

`-[CaptureManager captureExtensionForImage:]`, `0x101328f58..0x101329050`:

| Address | Operation |
| --- | --- |
| `101328f70..101328f98` | Reads image property `0x012F00BE`, then `value.valueString`. |
| `101328fb0` | Missing string also takes the preference fallback. |
| `101328fb8..101328fd8` | Gets `camera.isPhaseOne`; false preserves the supplied image extension, true takes the preference fallback. |
| `101328fe4..101328ffc` | Reads `standardUserDefaults integerForKey:"CaptureExtension"`; key CFString is `101adcf48`. |
| `101329000..101329018` | Integer zero selects `_kTIFImageFileExtension`; **every nonzero value** selects `_kRAWImageFileExtension`. |
| `101329034..101329050` | Returns the selected replacement string. There is no JPEG/image-type/property exception in this method. |

`dyld_info -fixups` resolves GOT `1019d8d18` to
`AppCoreShared/_kTIFImageFileExtension` and `1019d8cb8` to
`AppCoreShared/_kRAWImageFileExtension`. In that framework, exported globals
`5bd5c0` and `5bd5b8` reference CFStrings containing **`tif`** and **`iiq`**.
No integer value of this preference selects `JPG`.

The chosen extension is consumed, not merely a UI preview:

- `CaptureManager::captureTokenNameDataWithVariant:tokens:forNextVariant:state:`
  calls `captureExtensionForImage:` at `10132409c` and passes its return as the
  `extension:` argument to `captureNameTokenDataWithTokens:variant:jobName:counter:cameraCounter:extension:document:destinationFolderName:samples:`
  at `1013242d8`.
- `nextCapturePathWithVariant:rootFolder:state:`, `101328cf4`, formats those
  tokens at `101328d60`. At `101328d80..101328d94`, a formatted filename with a
  three-character suffix is used directly; the actual `JPG` property is not
  appended to replace `iiq`.
- `handleCapturedImageWithCaptureCollection:mappedFilePath:state:` gets this
  path at `101329540`, makes it unique at `10132958c`, and renames the staged
  file at `1013295d4`. It later asks `imageWithPath:syncSettings:` at `101329730`
  to create/import the image. The observed ` 1` naming conflict suffix and `.iiq`
  output are consistent with these calls.

## Why changing camera identity metadata is not the fix

`-[CCWCamera _updatePropertiesFromProvider]`, `101072e8c`, reads property
`0x012D0001` **from its provider** at `101072ebc`, sets `providerName`, compares
the result with literal `Phase One` at `101072f34`, and sets `isPhaseOne` at
`101072f40`. `-[CCWCamera isPhaseOne]` (`1010781f0`) simply returns the stored
byte at object offset 9.

CaptureCore's `IQPCapture::CaptureProvider::Initialize` constructs this provider
property locally: `3a46e0..3a46ec` creates a ValueContainer from UTF-32 literal
`Phase One` at `87cba8`; `3a4704..3a4714` supplies property ID `0x012D0001` to
the property constructor. The normal incoming image filename and image/camera
manufacturer properties do not supply that value.

## Remaining options and limits

The observed firmware transport completed byte delivery, but **IQP EndAck still
does not prove Capture One import**. More firmware retries, repeated RAW sends,
changing Exif, or another value of `CaptureExtension` do not repair this naming
decision. A transport-only firmware change must not be described as verified
JPEG tether support in this Capture One configuration.

The native naming code has fallback paths using the actual image extension
when the tokens object is nil (`101328e4c..101328ef4`) or the formatted result
lacks a three-character suffix (`101328d98..101328e04`). A separate read-only
trace, below, establishes that an **empty Format field** uses the second path.
The parent task subsequently saved that UI configuration and observed the
`EmptyName` sample. One subsequent user-triggered 4K IIQ+JPEG capture passed
automatic naming, import and JPEG preview; no agent triggered a capture.
A literal `.JPG` naming pattern for every capture
would also misname RAW and is not an established mixed-format solution.

No firmware-controlled image-type or format signal bypassing the inspected
override has been found. The empty-format host configuration below subsequently
passed one real 4K IIQ+JPEG capture including import/display. This does not make
the original nonempty naming configuration compatible.

## Temporary host workaround: empty naming format

This is an application naming configuration workaround, not a transparent
firmware fix. It sacrifices the existing custom basename and camera-counter
naming. In **Next Capture Naming**, edit the naming **Format**, remove all
tokens/text, and save the empty format. The sample should read **`EmptyName`**
in the inspected installation. The Name field need not be cleared because the
empty format no longer consumes its Name token.

Static control flow predicts `EmptyName.IIQ` for RAW and `EmptyName.JPG` for
JPEG, with normal filename-conflict handling on later captures. On 2026-10-13,
the user made one new 4K IIQ+JPEG capture and reported no error. The investigator
confirmed both correctly named files, two new Capture One thumbnails, and the
selected JPEG preview. The JPEG is 3840×2880 and 1,736,923 bytes; it was not
manually copied or renamed for this test. File hashes and the limited acceptance
scope are in [the device observation](../../../docs/verification_7.0.28/TETHER_DEVICE_OBSERVATION.json).
Repeated-pair suffix alignment, JPEG Only, 24MP, no-card, reconnect and other
capture/composition modes remain unverified.

To restore the previous behavior, select the original **Name and Camera
Counter** format preset in that same dialog. The existing Name value was
retained. Restoring the preset also restores the extension override described
above; it does not fix JPEG import under the original naming configuration.

Exact branch and persistence evidence:

| Function / address | Empty-format behavior |
| --- | --- |
| `tokensForSessionDocument`, `101324808` | Gets the document-specific `CaptureNamingInspectorTokenFormatKey` through `tokenFormatKeyWithDocument:` (`101117674`), then `NSUserDefaults arrayForKey:`. A nil key or nil array returns nil. **An empty array remains non-nil**, so it is not the nil-tokens fallback. |
| `NamingInspectorTool::tokenFieldDidEndEditing:tokenIdentifier:`, `10102a71c` | Passes the edited field array through token adjustment, then `setTokens:` at `10102a7cc`. |
| `TokenParser::adjustedTokensAfterEditWithTokens:validTokens:`, `262280` | Starts an empty array and copies/normalizes existing elements. Zero elements returns an empty array at `2623e8`; no default token is inserted. |
| `NextCaptureNamingInspectorTool::setTokens:`, `101115694` | Saves the collection token format, then calls the superclass setter. |
| `NamingInspectorTool::setTokens:`, `10102a144` | Saves the supplied array with `setObject:forKey:` at `10102a2d4`. No minimum-count check or default-token replacement. |
| `TokenParser::formattedPathWithTokenData:isFileName:`, `262468` | Calls the general formatter with **isPath=false, isFileName=true**. |
| `formattedStringWithTokens:info:isPath:isFileName:`, `25b1f0` | Empty tokens produce an empty string. At `25cb08` it skips the extension append block (`25cd84..25ce04`), reaches `25ce80`, and because isPath=false and length=0 calls `defaultNameForBlankTokenString` at `25cec0`. |
| `defaultNameForBlankTokenString`, `25a838` | Returns the main bundle's localized `EmptyName` key (CFString `5fed10`). The fallback basename is returned **without** the forced IIQ/TIF extension. |
| `nextCapturePathWithVariant:rootFolder:state:`, `101328d80..101328e04` | `EmptyName` has no three-character suffix; the method appends actual image property `0x012F00BE`, preserving each image's `IIQ` or `JPG`. |
| `updateCounterTokensWithState:`, `101327588` | Does not fill an empty array. No camera tokens means the replacement helper returns false; `validateNonCameraCounters:forCounterValue:` (`25f1c8`) skips its empty enumeration to `25f4d4` and returns false. `10132762c` then exits without rewriting tokens. |
| `10132958c`, `1013295d4` | The result still goes through `makeUniqueImageFilePath:` and the normal staged-file rename. |

For any **nonempty** formatted basename, the formatter instead appends
`ExtensionKey` using format `.%@` at `25ce04`. In this Phase One path that key
contains the earlier forced `iiq`/`tif`, regardless of whether the user includes
an extension-looking literal in Format. Deleting an imagined extension token
while leaving a normal Name/Counter pattern therefore cannot reach this
workaround.

## Input identity

- Main executable universal SHA-256:
  `20c7314b2adf0b23bf212a14caaccbdcc42d71c9432f7255357fc1f4c54e5169`;
  arm64 SHA-256:
  `2c351ed5ecacd08f1cc3b6c7aa0d07fdd96327e4b1a9e1a9f53194a3266c271f`.
- P1CaptureCoreObjC universal SHA-256:
  `bfda616e927594f2a316c0d051fdd1c4003bbb4cb5986b15b1abf9965c21a3f2`;
  arm64 SHA-256:
  `c970a119480c4353b0be720dfb7e2e850335cc3a76f1b366a45fcc9f6d9a46c2`.
- AppCoreShared universal SHA-256:
  `b2a440aa1c4b0e137bdc57e1cde3a747e42b4ffb58a3fa8bf9ce2bb724d86987`;
  arm64 SHA-256:
  `1bbf17f17e9b957adec007c1122a13a1de8703e495eb04ebc795d7ab2817af18`.
