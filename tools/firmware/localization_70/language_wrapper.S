#include "title_ids.h"
.text
.p2align 2
.global iq4_l10n_language_wrapper_70
.type iq4_l10n_language_wrapper_70,%function
iq4_l10n_language_wrapper_70:
.cfi_startproc
 cmp w1,#116
 b.eq .Lmanual84
 cmp w1,#IQ4_PRIVATE_TITLE_FIRST70
 b.lo .Lfactory70
 cmp w1,#IQ4_PRIVATE_TITLE_LAST70
 b.hi .Lfactory70
 /* AAPCS64 const char* GetText(Language*, int): tail return, x0/x1 and
  * caller LR unchanged. Extension title IDs and Custom 3 (116) are admitted. */
.Lmanual84:
 b iq4_l10n_title_text_70
.Lfactory70:
 /* Exact overwritten original instruction; continue inside the factory
  * function with all original argument registers and stack layout intact. */
 sub sp,sp,#0x10
.cfi_def_cfa_offset 16
 b iq4_stock_language_resume_70
.cfi_endproc
.size iq4_l10n_language_wrapper_70,.-iq4_l10n_language_wrapper_70
.section .note.GNU-stack,"",%progbits
