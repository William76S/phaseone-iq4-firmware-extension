# Anti-flicker frequency in the camera status bar

Adds one read-only frequency label after the native SD icon. The existing
left stack supplies alignment and spacing. The stock main-screen layout is
battery, camera, XQD, SD with20-pixel margins/gaps; other original status
icons and the right-aligned connection/capacity stack are unchanged.

The active shutter route determines the setting and colour:

- Electronic shutter: CameraEventGroup anti-flicker value50 or60, yellow.
- XF mechanical capture: enabled XfAntiFlickeringFrequency50 or60, native
  UI blue(0,174,239).
- Off, unsupported value, unknown ownership or no applicable route: blank.

The original program synchronizes these settings. The indicator therefore
shows one current route, not duplicate mirrored frequencies. Electronic
selection follows the factory branch: ShutterMode2, or TechCam camera type3
with TechCamES enabled. It is a setting indicator, not a scene-frequency
measurement, and never changes exposure or anti-flicker properties.

## Native integration and lifetime

The single replacement at0x551fc4 wraps the original status-layout call
0x55227c exactly once, preserving its exceptions. Only the known800-pixel
status bar with SD last in the left native stack receives the caption.
UI context offsets0x20/0x40 identify the camera/XF event groups, each verified
against exact property vtables. The status bar already owns a queued observer;
the extension subscribes it to the six relevant setting events and preserves
all existing notifications. No polling thread, timer, card access or capture
hook is added.

A native text control uses the existing font manager, font3 and a64-pixel
slot. Empty text hides the caption. Colour changes explicitly invalidate the
control even when the frequency text remains the same. Two equal reads reject
a setting snapshot that changes halfway through observation.

Only status-bar destructor slots and its queued notification slot are derived.
RTTI, other methods and native subscriptions remain intact. The original
status destructor removes all subscriptions and destroys the caption through
its normal child tree; the small extension registry is cleared before native
destruction. Allocation/admission failure keeps the original screen usable.
Unknown partial native ownership is not freed by a guessed cleanup.

`check_original.py` binds the setting metadata(Off/50/60), factory electronic
selection and XF synchronization, UI context fields, layout, typed getters,
queued notification and native text methods to the exact stock User.
The final User is checked against the same windows and the registered hook.
Host tests mock native services; camera placement and gestures remain device
acceptance work.
