.text
.p2align 2
/* Mid-function B replacement. Original XfCameraInterface frame and LR remain
 * live; preserve all volatile registers/NZCV across the extension predicate. */
.macro delay_restore_105
 ldp q0,q1,[sp,#0xb0]
 ldp q2,q3,[sp,#0xd0]
 ldp q4,q5,[sp,#0xf0]
 ldp q6,q7,[sp,#0x110]
 ldr x0,[sp,#0xa8]
 msr nzcv,x0
 ldp x1,x2,[sp,#0x10]
 ldp x3,x4,[sp,#0x20]
 ldp x5,x6,[sp,#0x30]
 ldp x7,x8,[sp,#0x40]
 ldp x9,x10,[sp,#0x50]
 ldp x11,x12,[sp,#0x60]
 ldp x13,x14,[sp,#0x70]
 ldp x15,x16,[sp,#0x80]
 ldp x17,x18,[sp,#0x90]
 ldr x0,[sp,#0xa0]
 ldp x29,x30,[sp],#0x140
.endm
.global iq4_delay_tick_wrapper_105
.type iq4_delay_tick_wrapper_105,%function
iq4_delay_tick_wrapper_105:
 .cfi_startproc
 stp x29,x30,[sp,#-0x140]!
 .cfi_def_cfa_offset 0x140
 .cfi_offset x29,-0x140
 .cfi_offset x30,-0x138
 stp x1,x2,[sp,#0x10]
 stp x3,x4,[sp,#0x20]
 stp x5,x6,[sp,#0x30]
 stp x7,x8,[sp,#0x40]
 stp x9,x10,[sp,#0x50]
 stp x11,x12,[sp,#0x60]
 stp x13,x14,[sp,#0x70]
 stp x15,x16,[sp,#0x80]
 stp x17,x18,[sp,#0x90]
 str x0,[sp,#0xa0]
 mrs x0,nzcv
 str x0,[sp,#0xa8]
 stp q0,q1,[sp,#0xb0]
 stp q2,q3,[sp,#0xd0]
 stp q4,q5,[sp,#0xf0]
 stp q6,q7,[sp,#0x110]
 ldr x0,[sp,#0x1c8]
 bl iq4_delay_tick_gate_105
 cbnz w0,1f
 delay_restore_105
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 ldr x0,[sp,#0x88]
 b iq4_delay_native_tick_continue_105
1:
 .cfi_def_cfa_offset 0x140
 .cfi_offset x29,-0x140
 .cfi_offset x30,-0x138
 delay_restore_105
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_delay_native_event_continue_105
 .cfi_endproc
.size iq4_delay_tick_wrapper_105,.-iq4_delay_tick_wrapper_105
/* Exact BL UInt getter call. The stock caller's live frame owns self+88;
 * provide it as the added second argument and retain the original LR. */
.global iq4_delay_start_wrapper_105
.type iq4_delay_start_wrapper_105,%function
iq4_delay_start_wrapper_105:
 .cfi_startproc
 ldr x1,[sp,#0x88]
 b iq4_delay_capture_start_105
 .cfi_endproc
.size iq4_delay_start_wrapper_105,.-iq4_delay_start_wrapper_105
/* Exact initial CMP site. The following original B.LS remains unchanged:
 * <=999ms captures directly; 1000..30000ms arms the original one-second
 * timer. Preserve all general registers, stack and LR; replace NZCV only. */
.global iq4_delay_threshold_wrapper_121
.type iq4_delay_threshold_wrapper_121,%function
iq4_delay_threshold_wrapper_121:
 .cfi_startproc
 cmp w0,#999
 b iq4_delay_native_threshold_continue_121
 .cfi_endproc
.size iq4_delay_threshold_wrapper_121,.-iq4_delay_threshold_wrapper_121
.section .note.GNU-stack,"",%progbits
