.text
.p2align 2
/* BL replacements: the caller's original stack and callee-saved registers
 * are still live. Tail calls retain its LR and native unwind frame. */
.global iq4_standby_external_wait_wrapper_96
.type iq4_standby_external_wait_wrapper_96,%function
iq4_standby_external_wait_wrapper_96:
 .cfi_startproc
 ldr x3, [sp, #0x238]
 mov w4, w25
 mov x5, x24
 mov w6, #1
 b iq4_standby_snapshot_wait_96
 .cfi_endproc
.size iq4_standby_external_wait_wrapper_96,.-iq4_standby_external_wait_wrapper_96
.global iq4_standby_virtual_wait_wrapper_96
.type iq4_standby_virtual_wait_wrapper_96,%function
iq4_standby_virtual_wait_wrapper_96:
 .cfi_startproc
 ldr x3, [sp, #0x238]
 mov w4, w25
 mov x5, x24
 mov w6, #0
 b iq4_standby_snapshot_wait_96
 .cfi_endproc
.size iq4_standby_virtual_wait_wrapper_96,.-iq4_standby_virtual_wait_wrapper_96

/* 6b2604: preserve every integer/vector argument to the native variadic log.
 * The manager is the original caller's [sp+0x28], not a retained interface.
 * Restore SP/LR before the tail call so native exceptions keep their frame. */
.global iq4_standby_reject_wrapper_96
.type iq4_standby_reject_wrapper_96,%function
iq4_standby_reject_wrapper_96:
 .cfi_startproc
 stp x29,x30,[sp,#-0xe0]!
 .cfi_def_cfa_offset 0xe0
 .cfi_offset x29,-0xe0
 .cfi_offset x30,-0xd8
 mov x29,sp
 stp x0,x1,[sp,#0x10]
 stp x2,x3,[sp,#0x20]
 stp x4,x5,[sp,#0x30]
 stp x6,x7,[sp,#0x40]
 str x8,[sp,#0x50]
 stp q0,q1,[sp,#0x60]
 stp q2,q3,[sp,#0x80]
 stp q4,q5,[sp,#0xa0]
 stp q6,q7,[sp,#0xc0]
 ldr x0,[sp,#0x108]
 bl iq4_standby_request_rejected_96
 ldp q0,q1,[sp,#0x60]
 ldp q2,q3,[sp,#0x80]
 ldp q4,q5,[sp,#0xa0]
 ldp q6,q7,[sp,#0xc0]
 ldp x0,x1,[sp,#0x10]
 ldp x2,x3,[sp,#0x20]
 ldp x4,x5,[sp,#0x30]
 ldp x6,x7,[sp,#0x40]
 ldr x8,[sp,#0x50]
 ldp x29,x30,[sp],#0xe0
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_standby_native_reject_log_96
 .cfi_endproc
.size iq4_standby_reject_wrapper_96,.-iq4_standby_reject_wrapper_96

.global iq4_standby_power_write_wrapper_96
.type iq4_standby_power_write_wrapper_96,%function
iq4_standby_power_write_wrapper_96:
 .cfi_startproc
 stp x29,x30,[sp,#-0x30]!
 .cfi_def_cfa_offset 0x30
 .cfi_offset x29,-0x30
 .cfi_offset x30,-0x28
 mov x29,sp
 stp x0,x1,[sp,#0x10]
 str x2,[sp,#0x20]
 bl iq4_standby_power_gate_96
 cbz w0,1f
 ldp x0,x1,[sp,#0x10]
 ldr x2,[sp,#0x20]
 ldp x29,x30,[sp],#0x30
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 b iq4_standby_native_pl_write_96
1:
 .cfi_def_cfa_offset 0x30
 .cfi_offset x29,-0x30
 .cfi_offset x30,-0x28
 ldp x29,x30,[sp],#0x30
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 /* This callsite follows the original unsaved/override checks. Deferring
  * only for an active CM/Done callback is not an unsaved photograph: the
  * native dialog formats its first line as 1 of total, even for total zero.
  * Keep the original stack snapshots and every real saving path intact.
  * The manager's existing deferred retry rechecks both native counts before
  * it can shut down; a late RAW/JPEG publication is never discarded here. */
 ldp w9,w10,[sp,#0x38]
 orr w9,w9,w10
 cbnz w9,2f
 b iq4_standby_native_power_return_109
2:
 /* Nonzero counts retain the original Pending=true branch and 0x40 frame. */
 b iq4_standby_native_power_defer_96
 .cfi_endproc
.size iq4_standby_power_write_wrapper_96,.-iq4_standby_power_write_wrapper_96

.global iq4_standby_power_entry_96
.type iq4_standby_power_entry_96,%function
iq4_standby_power_entry_96:
 .cfi_startproc
 stp x29,x30,[sp,#-0x20]!
 .cfi_def_cfa_offset 0x20
 .cfi_offset x29,-0x20
 .cfi_offset x30,-0x18
 stp x0,x1,[sp,#0x10]
 mov w0,w1
 bl iq4_standby_power_request_96
 mov w1,w0
 ldr x0,[sp,#0x10]
 ldp x29,x30,[sp],#0x20
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 stp x29,x30,[sp,#-0x40]!
 .cfi_def_cfa_offset 0x40
 .cfi_offset x29,-0x40
 .cfi_offset x30,-0x38
 b iq4_standby_native_power_resume_96
 .cfi_endproc
.size iq4_standby_power_entry_96,.-iq4_standby_power_entry_96

.global iq4_standby_thermal_entry_96
.type iq4_standby_thermal_entry_96,%function
iq4_standby_thermal_entry_96:
 .cfi_startproc
 stp x29,x30,[sp,#-0x20]!
 .cfi_def_cfa_offset 0x20
 .cfi_offset x29,-0x20
 .cfi_offset x30,-0x18
 str x0,[sp,#0x10]
 bl iq4_standby_emergency_96
 ldr x0,[sp,#0x10]
 ldp x29,x30,[sp],#0x20
 .cfi_def_cfa_offset 0
 .cfi_restore x29
 .cfi_restore x30
 stp x29,x30,[sp,#-0x20]!
 .cfi_def_cfa_offset 0x20
 .cfi_offset x29,-0x20
 .cfi_offset x30,-0x18
 b iq4_standby_native_thermal_resume_96
 .cfi_endproc
.size iq4_standby_thermal_entry_96,.-iq4_standby_thermal_entry_96
.section .note.GNU-stack,"",%progbits

/* The display gate belongs to the same native standby bridge object. */
#include "draw_wrappers.S"
