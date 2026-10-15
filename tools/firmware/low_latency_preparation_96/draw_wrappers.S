.text
.p2align 2
/* Mid-function B replacement. Original UiBoolButton draw frame and LR remain
 * live; preserve all volatile registers/NZCV across the extension predicate. */
.macro standby_draw_restore_106
 ldp q0,q1,[sp,#0xb0]
 ldp q2,q3,[sp,#0xd0]
 ldp q4,q5,[sp,#0xf0]
 ldp q6,q7,[sp,#0x110]
 ldp q8,q9,[sp,#0x130]
 ldp q10,q11,[sp,#0x150]
 ldp q12,q13,[sp,#0x170]
 ldp q14,q15,[sp,#0x190]
 ldp q16,q17,[sp,#0x1b0]
 ldp q18,q19,[sp,#0x1d0]
 ldp q20,q21,[sp,#0x1f0]
 ldp q22,q23,[sp,#0x210]
 ldp q24,q25,[sp,#0x230]
 ldp q26,q27,[sp,#0x250]
 ldp q28,q29,[sp,#0x270]
 ldp q30,q31,[sp,#0x290]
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
 ldp x29,x30,[sp]
 add sp,sp,#0x2c0
.endm
.global iq4_standby_button_draw_wrapper_106
.type iq4_standby_button_draw_wrapper_106,%function
iq4_standby_button_draw_wrapper_106:
 .cfi_startproc
 sub sp,sp,#0x2c0
 stp x29,x30,[sp]
 .cfi_def_cfa_offset 0x2c0
 .cfi_offset x29,-0x2c0
 .cfi_offset x30,-0x2b8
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
 stp q8,q9,[sp,#0x130]
 stp q10,q11,[sp,#0x150]
 stp q12,q13,[sp,#0x170]
 stp q14,q15,[sp,#0x190]
 stp q16,q17,[sp,#0x1b0]
 stp q18,q19,[sp,#0x1d0]
 stp q20,q21,[sp,#0x1f0]
 stp q22,q23,[sp,#0x210]
 stp q24,q25,[sp,#0x230]
 stp q26,q27,[sp,#0x250]
 stp q28,q29,[sp,#0x270]
 stp q30,q31,[sp,#0x290]
 ldr x0,[sp,#0x308]
 bl iq4_standby_button_overlay_106
 cbnz w0,1f
 standby_draw_restore_106
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 ldr x2,[sp,#0x48]
 b iq4_standby_button_draw_continue_106
1:
 .cfi_def_cfa_offset 0x2c0
 .cfi_offset x29,-0x2c0
 .cfi_offset x30,-0x2b8
 standby_draw_restore_106
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_standby_button_draw_return_106
 .cfi_endproc
.size iq4_standby_button_draw_wrapper_106,.-iq4_standby_button_draw_wrapper_106

/* UiImageControl mid-draw: native background temporary has been destroyed;
 * skip only the separate elapsed-state glyph and return the original rect. */
.global iq4_standby_image_draw_wrapper_108
.type iq4_standby_image_draw_wrapper_108,%function
iq4_standby_image_draw_wrapper_108:
 .cfi_startproc
 sub sp,sp,#0x2c0
 stp x29,x30,[sp]
 .cfi_def_cfa_offset 0x2c0
 .cfi_offset x29,-0x2c0
 .cfi_offset x30,-0x2b8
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
 stp q8,q9,[sp,#0x130]
 stp q10,q11,[sp,#0x150]
 stp q12,q13,[sp,#0x170]
 stp q14,q15,[sp,#0x190]
 stp q16,q17,[sp,#0x1b0]
 stp q18,q19,[sp,#0x1d0]
 stp q20,q21,[sp,#0x1f0]
 stp q22,q23,[sp,#0x210]
 stp q24,q25,[sp,#0x230]
 stp q26,q27,[sp,#0x250]
 stp q28,q29,[sp,#0x270]
 stp q30,q31,[sp,#0x290]
 ldr x0,[sp,#0x308]
 bl iq4_standby_image_overlay_108
 cbnz w0,1f
 standby_draw_restore_106
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 ldr x0,[sp,#0x48]
 b iq4_standby_image_draw_continue_108
1:
 .cfi_def_cfa_offset 0x2c0
 .cfi_offset x29,-0x2c0
 .cfi_offset x30,-0x2b8
 standby_draw_restore_106
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_standby_image_draw_return_108
 .cfi_endproc
.size iq4_standby_image_draw_wrapper_108,.-iq4_standby_image_draw_wrapper_108


.section .note.GNU-stack,"",%progbits
