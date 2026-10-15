.text
.p2align 2
/* Mid-function B replacement. Original UiBoolButton draw frame and LR remain
 * live; preserve all volatile registers/NZCV across the extension predicate. */
.macro standby_draw_restore_106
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
.global iq4_standby_button_draw_wrapper_106
.type iq4_standby_button_draw_wrapper_106,%function
iq4_standby_button_draw_wrapper_106:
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
 ldr x0,[sp,#0x188]
 bl iq4_standby_button_overlay_106
 cbnz w0,1f
 standby_draw_restore_106
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 ldr x2,[sp,#0x48]
 b iq4_standby_button_draw_continue_106
1:
 .cfi_def_cfa_offset 0x140
 .cfi_offset x29,-0x140
 .cfi_offset x30,-0x138
 standby_draw_restore_106
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_standby_button_draw_return_106
 .cfi_endproc
.size iq4_standby_button_draw_wrapper_106,.-iq4_standby_button_draw_wrapper_106

.section .note.GNU-stack,"",%progbits
