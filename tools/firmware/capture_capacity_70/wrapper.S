.text
.p2align 2
.global iq4_capacity_read_wrapper_70
.type iq4_capacity_read_wrapper_70,%function
iq4_capacity_read_wrapper_70:
 .cfi_startproc
 .cfi_def_cfa sp,0
 /* Original ImagesInfo::refresh saved this at SP+18 in its 20-byte frame.
  * X0 is the native StorageCapacity event. The tail branch preserves LR and
  * the caller's frame; the C++ helper follows AAPCS64 and returns W0. */
 ldr x1,[sp,#0x18]
 b iq4_capacity_read_ui_70
 .cfi_endproc
.size iq4_capacity_read_wrapper_70,.-iq4_capacity_read_wrapper_70
.section .note.GNU-stack,"",%progbits
