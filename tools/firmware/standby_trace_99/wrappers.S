.text
.p2align 2
/* At stock 7898e0: x0 is the unchanged Event. Locals belong to 789728's
 * original 0x50-byte frame; no native stack/owner is changed here. */
.global iq4_standby_trace_pl_wrapper_99
.type iq4_standby_trace_pl_wrapper_99,%function
iq4_standby_trace_pl_wrapper_99:
 .cfi_startproc
 ldr x1,[sp,#0x28]
 ldr w2,[sp,#0x4c]
 b iq4_standby_trace_pl_99
 .cfi_endproc
.size iq4_standby_trace_pl_wrapper_99,.-iq4_standby_trace_pl_wrapper_99
/* At stock 78b0c8: x0 property / w1 original sampled level are preserved.
 * Locals belong to IglooIQ4InterruptHandler::Process's native 0x50 frame. */
.global iq4_standby_trace_igloo_wrapper_99
.type iq4_standby_trace_igloo_wrapper_99,%function
iq4_standby_trace_igloo_wrapper_99:
 .cfi_startproc
 ldr x2,[sp,#0x18]
 ldr w3,[sp,#0x14]
 b iq4_standby_trace_igloo_99
 .cfi_endproc
.size iq4_standby_trace_igloo_wrapper_99,.-iq4_standby_trace_igloo_wrapper_99
.section .note.GNU-stack,"",%progbits
