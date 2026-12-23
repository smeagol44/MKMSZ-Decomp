# The sequencer keeps its own pair of interrupt helpers next to the
# library's. 80083C5C and 80083CA4 are the only calls.
.set noreorder
.set noat
.set nomacro
.text

# Clear the interrupt enable bit. Returns its previous value.
.globl interrupts_disable
interrupts_disable:
    mfc0 $t0, $12
    addiu $at, $zero, -2
    and $t1, $t0, $at
    mtc0 $t1, $12
    andi $v0, $t0, 1
    nop
    jr $ra
    nop

# Set the status bits that interrupts_disable returned.
.globl interrupts_restore
interrupts_restore:
    mfc0 $t0, $12
    nop
    or $t0, $t0, $a0
    mtc0 $t0, $12
    nop
    nop
    jr $ra
    nop
