/* Original 488a0c pair-return ABI. Unowned records replay the original frame. */
.text
.p2align 2
.global iq4_jpeg_preview_load_entry_78
.type iq4_jpeg_preview_load_entry_78,%function
iq4_jpeg_preview_load_entry_78:
.cfi_startproc
stp x29,x30,[sp,#-0x60]!
.cfi_def_cfa_offset 0x60
.cfi_offset x29,-0x60
.cfi_offset x30,-0x58
mov x29,sp
stp x0,x1,[sp,#0x10]
stp x2,x3,[sp,#0x20]
stp x4,x5,[sp,#0x30]
stp x6,x7,[sp,#0x40]
str x8,[sp,#0x50]
bl iq4_jpeg_preview_load_78
cmn x0,#2
b.eq .Lraw78
ldr x8,[sp,#0x50]
ldp x29,x30,[sp],#0x60
.cfi_def_cfa_offset 0
ret
.Lraw78:
.cfi_def_cfa_offset 0x60
ldp x0,x1,[sp,#0x10]
ldp x2,x3,[sp,#0x20]
ldp x4,x5,[sp,#0x30]
ldp x6,x7,[sp,#0x40]
ldr x8,[sp,#0x50]
ldp x29,x30,[sp],#0x60
stp x29,x30,[sp,#-0x70]!
.cfi_def_cfa_offset 0x70
.cfi_offset x29,-0x70
.cfi_offset x30,-0x68
b iq4_jpeg_preview_load_resume_78
.cfi_endproc
.size iq4_jpeg_preview_load_entry_78,.-iq4_jpeg_preview_load_entry_78
.section .note.GNU-stack,"",%progbits
