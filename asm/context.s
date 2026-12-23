# Context starts at controller + 8. Save RA, SP, FP, GP and S0..S7.
.set noreorder
.set noat
.set nomacro
.text

.macro save_context base
    sw $ra, 0(\base)
    sw $sp, 4(\base)
    sw $fp, 8(\base)
    sw $gp, 12(\base)
    .irp n,0,1,2,3,4,5,6,7
        sw $s\n, 16+4*\n(\base)
    .endr
.endm

.macro enter_context fp_offset
    addu $s0, $a0, $zero
    nop
    jal critical_enter_stub
    nop
    lw $gp, 12($s0)
    lw $fp, \fp_offset($s0)
    lw $sp, 4($s0)
    nop
    jal critical_leave_stub
    nop
.endm

.macro resume_context
    enter_context 8
    addu $a0, $s0, $zero
    nop
    lw $ra, 0($a0)
    .irp n,0,1,2,3,4,5,6,7
        lw $s\n, 16+4*\n($a0)
    .endr
    jr $ra
    nop
.endm

.globl context_save
context_save:
    save_context $a0
    jr $ra
    nop

.globl context_resume
context_resume:
    resume_context

.globl context_switch
context_switch:
    save_context $a1
    resume_context

# Restart reads both FP and SP from the stack field. No S-register reload.
.globl context_restart
context_restart:
    enter_context 4
    lw $ra, 0($s0)
    nop
    jr $ra
    nop

# Returns the caller's stack pointer. No call or address reference found.
.globl context_stack_pointer
context_stack_pointer:
    addu $v0, $sp, $zero
    nop
    jr $ra
    nop
