# Live View suspension and automatic standby restoration

7.1.10 preserves the Always On selection while Live View temporarily owns the
sensor. It does not implement simultaneous live preview and fully prepared
mechanical synchronization. The prior implementation treated a verified LV
admission rejection as a terminal environment failure and cleared the selection.

Internal states are Original (0), active (1), and LV suspension (2). The menu
continues to select Always On in state 2, with the bilingual status “Paused in LV”.
Shutter input uses effective activity, so native LV still/video controls work.
Only checked positive current LV members create a suspension. Other configuration
errors and explicit Original/UI Abort/power/thermal events prevent restoration.

The actual capture owner authorizes a no-RAW retirement only when it cancels
before body entry or before accepting a matching flush receipt. A concurrent
interface phase sample cannot authorize that exception. Retirement still needs
the exact real Done event and native idle/false-request cleanup. A real flush
receipt removes the exception; missing RAW after that receipt remains a failure.

The interface checks LV both before and after a native queue wait, because a
request can arrive during the wait before its CM Enable notification. After full
LV exit, it drains native events, validates all existing LV-off/readiness guards,
and uses a paused-to-active compare/exchange before publishing one new request.
It never clears a native Ready/LV/abort flag to manufacture admission.

Focused protocol cases exposed and fixed the post-wait arrival race, pre-body
cancellation identity gap, missing suspended LV type check, and accidental
preservation of non-LV environment failures. Formal host tests also cover
repeated visits, true/false/missing Done, flush races, RAW receipts, explicit
cancel, maintenance overlap and shutdown. OS events, hardware and sensor timing
are service fixtures. The device transition and first mechanical shot after LV
remain unverified. See the versioned source/build/host records in
`docs/verification_7.1.10/`; `REVIEW.md` retains the initial architecture review.
