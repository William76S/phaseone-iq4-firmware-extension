.text
.p2align 2
.macro touch_wrapper name
.global \name
.type \name,%function
\name:
 .cfi_startproc
 sub sp,sp,#0x30
 .cfi_def_cfa_offset 0x30
 stp x29,x30,[sp,#0x20]
 .cfi_offset x29,-16
 .cfi_offset x30,-8
 mov x29,sp
 .cfi_def_cfa_register x29
 stp x0,x1,[sp]
 ldr x2,[sp,#0x58] /* Originalbutton at parentSP+28. */
 mov x3,x19        /* Originalvirtual setter, not a guessed symbol. */
 bl iq4_f4_touch_edge_62
 cbnz w0,1f
 ldp x0,x1,[sp]
 ldp x29,x30,[sp,#0x20]
 .cfi_def_cfa sp,0x30
 .cfi_restore x29
 .cfi_restore x30
 add sp,sp,#0x30
 .cfi_def_cfa_offset 0
 br x19 /* Exact site+4 LR retained; original exceptions keep native unwind. */
1:
 .cfi_def_cfa x29,0x30
 .cfi_offset x29,-16
 .cfi_offset x30,-8
 ldp x29,x30,[sp,#0x20]
 .cfi_def_cfa sp,0x30
 .cfi_restore x29
 .cfi_restore x30
 add sp,sp,#0x30
 .cfi_def_cfa_offset 0
 ret
 .cfi_endproc
.size \name,.-\name
.endm
touch_wrapper iq4_f4_touch_down_wrapper_62
touch_wrapper iq4_f4_touch_up_wrapper_62

.global iq4_f4_xt_forward_wrapper_62
.type iq4_f4_xt_forward_wrapper_62,%function
iq4_f4_xt_forward_wrapper_62:
 .cfi_startproc
 sub sp,sp,#0x30
 .cfi_def_cfa_offset 0x30
 stp x29,x30,[sp,#0x20]
 .cfi_offset x29,-16
 .cfi_offset x30,-8
 mov x29,sp
 .cfi_def_cfa_register x29
 stp x0,x1,[sp]
 ldr x2,[sp,#0xb8] /* XfCameraInterface thread parentSP+88. */
 bl iq4_f4_xt_forward_62
 cbnz w0,1f
 ldp x0,x1,[sp]
 ldp x29,x30,[sp,#0x20]
 .cfi_def_cfa sp,0x30
 .cfi_restore x29
 .cfi_restore x30
 add sp,sp,#0x30
 .cfi_def_cfa_offset 0
 b iq4_f4_native_bool_set_62
1:
 .cfi_def_cfa x29,0x30
 .cfi_offset x29,-16
 .cfi_offset x30,-8
 ldp x29,x30,[sp,#0x20]
 .cfi_def_cfa sp,0x30
 .cfi_restore x29
 .cfi_restore x30
 add sp,sp,#0x30
 .cfi_def_cfa_offset 0
 ret
 .cfi_endproc
.size iq4_f4_xt_forward_wrapper_62,.-iq4_f4_xt_forward_wrapper_62
.section .note.GNU-stack,"",%progbits
