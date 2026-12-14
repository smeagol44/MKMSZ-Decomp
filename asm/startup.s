.set noat
.set noreorder
.section .startup, "ax"
.globl entry
entry:
    lui    $t0, %hi(bss_start)
    addiu  $t0, $t0, %lo(bss_start)
    lui    $t1, %hi(bss_size)
    addiu  $t1, $t1, %lo(bss_size)
.Lclear:
    sw     $zero, 0($t0)
    sw     $zero, 4($t0)
    addi   $t0, $t0, 8
    addi   $t1, $t1, -8
    bnez   $t1, .Lclear
     nop
    lui    $t2, %hi(resident_entry)
    addiu  $t2, $t2, %lo(resident_entry)
    lui    $sp, %hi(initial_sp)
    jr     $t2
     addiu $sp, $sp, %lo(initial_sp)
    .space 0x14
