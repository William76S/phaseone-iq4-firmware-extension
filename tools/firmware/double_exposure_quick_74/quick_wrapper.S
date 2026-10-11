.text
.p2align 2
.global iq4_de_quick_append_wrapper_74
.type iq4_de_quick_append_wrapper_74,%function
iq4_de_quick_append_wrapper_74:
    .cfi_startproc
    sub sp,sp,#0x40
    .cfi_def_cfa_offset 0x40
    stp x29,x30,[sp,#0x30]
    .cfi_offset x29,-16
    .cfi_offset x30,-8
    mov x29,sp
    .cfi_def_cfa_register x29
    stp x0,x1,[sp]
    /* Native LV ctor BL@519204: LV is [entry SP+B8]. */
    ldr x2,[sp,#0xf8]
    str x2,[sp,#0x10]
    bl iq4_stock_quick_append_01
    str x0,[sp,#0x18]
    ldp x0,x1,[sp]
    ldr x2,[sp,#0x10]
    bl iq4_ratio_quick_append_on_ui_01
    ldp x0,x1,[sp]
    ldr x2,[sp,#0x10]
    bl iq4_f4_quick_append_on_ui_62
    ldp x0,x1,[sp]
    ldr x2,[sp,#0x10]
    bl iq4_de_quick_append_on_ui_74
    ldr x0,[sp,#0x18]
    ldp x29,x30,[sp,#0x30]
    .cfi_def_cfa sp,0x40
    .cfi_restore x29
    .cfi_restore x30
    add sp,sp,#0x40
    .cfi_def_cfa_offset 0
    ret
    .cfi_endproc
.size iq4_de_quick_append_wrapper_74,.-iq4_de_quick_append_wrapper_74

.global iq4_de_quick_cleanup_wrapper_74
.type iq4_de_quick_cleanup_wrapper_74,%function
iq4_de_quick_cleanup_wrapper_74:
    .cfi_startproc
    sub sp,sp,#0x20
    .cfi_def_cfa_offset 0x20
    stp x29,x30,[sp,#0x10]
    .cfi_offset x29,-16
    .cfi_offset x30,-8
    mov x29,sp
    .cfi_def_cfa_register x29
    str x0,[sp]
    bl iq4_de_quick_cleanup_on_ui_74
    ldr x0,[sp]
    bl iq4_f4_lv_leaving_on_ui_62
    ldr x0,[sp]
    bl iq4_f4_quick_cleanup_on_ui_62
    ldr x0,[sp]
    bl iq4_ratio_quick_cleanup_on_ui_01
    ldr x0,[sp]
    ldp x29,x30,[sp,#0x10]
    .cfi_def_cfa sp,0x20
    .cfi_restore x29
    .cfi_restore x30
    add sp,sp,#0x20
    .cfi_def_cfa_offset 0
    b iq4_stock_quick_dialog_dtor_01
    .cfi_endproc
.size iq4_de_quick_cleanup_wrapper_74,.-iq4_de_quick_cleanup_wrapper_74
.p2align 2
.global iq4_pc_quick_append_wrapper_90
.type iq4_pc_quick_append_wrapper_90,%function
iq4_pc_quick_append_wrapper_90:
    .cfi_startproc
    sub sp,sp,#0x40
    .cfi_def_cfa_offset 0x40
    stp x29,x30,[sp,#0x30]
    .cfi_offset x29,-16
    .cfi_offset x30,-8
    mov x29,sp
    .cfi_def_cfa_register x29
    stp x0,x1,[sp]
    /* Native LV ctor BL@51924c: LV is [entry SP+B8]. */
    ldr x2,[sp,#0xf8]
    str x2,[sp,#0x10]
    bl iq4_stock_quick_append_01
    str x0,[sp,#0x18]
    ldp x0,x1,[sp]
    ldr x2,[sp,#0x10]
    bl iq4_pc_quick_append_90
    ldr x0,[sp,#0x18]
    ldp x29,x30,[sp,#0x30]
    .cfi_def_cfa sp,0x40
    .cfi_restore x29
    .cfi_restore x30
    add sp,sp,#0x40
    .cfi_def_cfa_offset 0
    ret
    .cfi_endproc
.size iq4_pc_quick_append_wrapper_90,.-iq4_pc_quick_append_wrapper_90

.section .note.GNU-stack,"",%progbits
