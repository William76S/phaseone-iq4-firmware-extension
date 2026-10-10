/* Enlarge only native clean-source configuration. Keep factory fit-to-LCD
 * Rectangle640x480, zoom baseline, owner, crop and LCD composition unchanged.
 * All three wrappers are leaves: x0..x8, SP, LR and callee-saved registers stay
 * unchanged except the documented size/dimension argument. Original callee
 * returns directly to its original caller, including exception/unwind paths. */
.text
.p2align 2
.macro guard_contract fallback
 adr x9,.Lresolution_pins_65
1:
 ldp w10,w11,[x9],#8
 cbz w10,2f
 ldr w12,[x10]
 cmp w12,w11
 b.ne \fallback
 b 1b
2:
.endm
.macro size_wrapper name,expected_lr
.global \name
.type \name,%function
\name:
 .cfi_startproc
 movz x9,#(\expected_lr & 0xffff)
 movk x9,#(\expected_lr >> 16),lsl #16
 cmp x30,x9
 b.ne 3f
 cmp w1,#640
 b.ne 3f
 cmp w2,#480
 b.ne 3f
 adrp x9,iq4_f4_resolution_high_66
 add x9,x9,:lo12:iq4_f4_resolution_high_66
 ldar w9,[x9]
 cbz w9,3f
 guard_contract 3f
 mov w1,#1024
 mov w2,#768
3:
 b iq4_f4_original_size_ctor_65
 .cfi_endproc
.size \name,.-\name
.endm
size_wrapper iq4_f4_lv_config_size_65,0x52039c
size_wrapper iq4_f4_lv_unzoom_size_65,0x51e820
.global iq4_f4_lv_start_request_65
.type iq4_f4_lv_start_request_65,%function
iq4_f4_lv_start_request_65:
 .cfi_startproc
 movz x9,#0x0410
 movk x9,#0x52,lsl #16
 cmp x30,x9
 b.ne 3f
 cmp w3,#640
 b.ne 3f
 cmp w4,#1
 b.ne 3f
 adrp x9,iq4_f4_resolution_high_66
 add x9,x9,:lo12:iq4_f4_resolution_high_66
 ldar w9,[x9]
 cbz w9,3f
 guard_contract 3f
 mov w3,#1024
3:
 b iq4_f4_original_set_config_65
 .cfi_endproc
.size iq4_f4_lv_start_request_65,.-iq4_f4_lv_start_request_65
#include "../f4_resolution_66/guard_table.inc"
.section .note.GNU-stack,"",%progbits
