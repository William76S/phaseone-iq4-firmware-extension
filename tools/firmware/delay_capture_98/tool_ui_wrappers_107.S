.text
.p2align 2
/* Each exact native constructor receives five overflow slots. Preserve them
 * for the original constructor, then register the resulting control. */
.macro tool_ctor_107 name,manager_offset,dialog_offset,kind
.global \name
.type \name,%function
\name:
 .cfi_startproc
 sub sp,sp,#0x80
 .cfi_def_cfa_offset 0x80
 stp x29,x30,[sp,#0x30]
 .cfi_offset x29,-0x50
 .cfi_offset x30,-0x48
 str x0,[sp,#0x40]
 ldp x9,x10,[sp,#0x80]
 stp x9,x10,[sp]
 ldp x9,x10,[sp,#0x90]
 stp x9,x10,[sp,#0x10]
 ldr x9,[sp,#0xa0]
 str x9,[sp,#0x20]
 bl iq4_delay_tool_native_ctor_107
 str x0,[sp,#0x48]
 ldr x0,[sp,#0x40]
 ldr x1,[sp,#\manager_offset]
 ldr x2,[sp,#\dialog_offset]
 mov w3,#\kind
 bl iq4_delay_tool_register_107
 ldr x0,[sp,#0x48]
 ldp x29,x30,[sp,#0x30]
 add sp,sp,#0x80
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 ret
 .cfi_endproc
.size \name,.-\name
.endm
tool_ctor_107 iq4_delay_tool_fa_ctor_wrapper_107,0x108,0x118,1
tool_ctor_107 iq4_delay_tool_dual_ctor_wrapper_107,0x118,0x128,2

/* Mid-draw B bridges preserve all GPR caller values, all SIMD registers and
 * NZCV across optional rendering and snapshot queries. */
.macro tool_draw_save_107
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
.endm
.macro tool_draw_restore_107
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
.global iq4_delay_tool_draw_wrapper_107
.type iq4_delay_tool_draw_wrapper_107,%function
iq4_delay_tool_draw_wrapper_107:
 .cfi_startproc
 tool_draw_save_107
 ldr x0,[sp,#0x308]
 ldr x1,[sp,#0x300]
 ldr x2,[sp,#0x2f8]
 ldr x3,[sp,#0x508]
 bl iq4_delay_tool_draw_107
 cbnz w0,1f
 tool_draw_restore_107
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 strb w0,[sp,#0x25e]
 b iq4_delay_tool_draw_continue_107
1:
 .cfi_def_cfa_offset 0x2c0
 .cfi_offset x29,-0x2c0
 .cfi_offset x30,-0x2b8
 tool_draw_restore_107
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_delay_tool_draw_return_107
 .cfi_endproc
.size iq4_delay_tool_draw_wrapper_107,.-iq4_delay_tool_draw_wrapper_107

.global iq4_delay_tool_label_wrapper_107
.type iq4_delay_tool_label_wrapper_107,%function
iq4_delay_tool_label_wrapper_107:
 .cfi_startproc
 tool_draw_save_107
 ldr x0,[sp,#0x308]
 ldr x1,[sp,#0x300]
 ldr x2,[sp,#0x2f8]
 ldr x3,[sp,#0x4c0]
 bl iq4_delay_tool_label_107
 cbnz w0,1f
 tool_draw_restore_107
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 ldr x0,[sp,#0x218]
 b iq4_delay_tool_label_continue_107
1:
 .cfi_def_cfa_offset 0x2c0
 .cfi_offset x29,-0x2c0
 .cfi_offset x30,-0x2b8
 tool_draw_restore_107
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_delay_tool_label_return_107
 .cfi_endproc
.size iq4_delay_tool_label_wrapper_107,.-iq4_delay_tool_label_wrapper_107

.global iq4_delay_tool_event_wrapper_107
.type iq4_delay_tool_event_wrapper_107,%function
iq4_delay_tool_event_wrapper_107:
 .cfi_startproc
 tool_draw_save_107
 ldr x0,[sp,#0x2e8]
 ldr x1,[sp,#0x2e0]
 bl iq4_delay_tool_event_107
 tool_draw_restore_107
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 nop
 b iq4_delay_tool_event_continue_107
 .cfi_endproc
.size iq4_delay_tool_event_wrapper_107,.-iq4_delay_tool_event_wrapper_107
.section .note.GNU-stack,"",%progbits
