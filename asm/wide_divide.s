# 64-bit multiplication and division for the compiler. Values use two
# registers with the high word first: left in a0:a1, right in a2:a3,
# result in v0:v1. GCC calls the four public division entries when C
# code divides long long values.
#
# These routines call each other with private conventions. The return
# address then waits in t5 and no stack is used:
#   divide_by_wide  quotient in v0:v1, remainder in a0:a1
#   divide_by_word  quotient in v0:v1, remainder in t1
.set noreorder
.set noat
.set nomacro
.text

# wide = ~wide + 1. \carry gets the carry out of the low word.
.macro negate high, low, ones, carry
    addiu \ones, $zero, -1
    xor \low, \low, \ones
    xor \high, \high, \ones
    addiu \low, \low, 1
    sltiu \carry, \low, 1
.endm

# Make high:low positive. t0 holds the sign bit.
.macro absolute high, low
    and $t9, $t0, \high
    beqz $t9, 1f
    nop
    negate \high, \low, $t1, $t9
    addu \high, \high, $t9
1:
.endm

.macro shift_right_one high, low
    sll $t9, \high, 31
    srl \low, \low, 1
    or \low, \low, $t9
    srl \high, \high, 1
.endm

.macro divide_words dividend, divisor
    divu $zero, \dividend, \divisor
    bnez \divisor, 1f
    nop
    break 7
1:
.endm

.macro call_private target
    addu $t5, $ra, $zero
    jal \target
    nop
.endm

.balign 16
# Low 64 bits of a product. Unlike everything else here the low words
# come first in the arguments. No call was found.
.globl wide_multiply_low_first
wide_multiply_low_first:
    nop
    multu $a1, $a2
    mflo $t0
    nop
    nop
    multu $a0, $a3
    mflo $v1
    addu $t0, $t0, $v1
    nop
    multu $a0, $a2
    mflo $v1
    mfhi $v0
    jr $ra
    addu $v0, $v0, $t0

# Unsigned division by a divisor above 32 bits. The quotient fits in one
# word. Shift the divisor up to the dividend, then subtract back down.
.globl divide_by_wide
divide_by_wide:
    xor $v1, $v1, $v1
    sltu $t9, $a2, $a0
    bnez $t9, .Lalign
    nop
    bne $a0, $a2, .Lsmaller
    nop
    sltu $t9, $a3, $a1
    bnez $t9, .Lalign
    nop
    bne $a1, $a3, .Lsmaller
    nop
    # Equal values: quotient 1, remainder 0.
    xor $a1, $a1, $a1
    xor $a0, $a0, $a0
    addiu $v1, $zero, 1
    jr $ra
    xor $v0, $v0, $v0
.Lsmaller:
    jr $ra
    xor $v0, $v0, $v0

.Lalign:
    addiu $v0, $zero, 1             # quotient bit of the current shift
    lui $t0, 0x8000
.Lalign_step:
    and $t9, $a2, $t0
    bnez $t9, .Lsubtract
    nop
    srl $t9, $a3, 31
    sll $a2, $a2, 1
    or $a2, $a2, $t9
    sll $a3, $a3, 1
    sltu $t9, $a2, $a0
    bnez $t9, .Lalign_more
    nop
    bne $a0, $a2, .Lalign_undo
    nop
    sltu $t9, $a3, $a1
    beqz $t9, .Lalign_undo
    nop
.Lalign_more:
    j .Lalign_step
    sll $v0, $v0, 1
.Lalign_undo:
    shift_right_one $a2, $a3
.Lsubtract:
    sltu $t9, $a2, $a0
    bnez $t9, .Lfits
    nop
    bne $a0, $a2, .Lnext_bit
    nop
    sltu $t9, $a1, $a3
    bnez $t9, .Lnext_bit
    nop
.Lfits:
    sltu $t9, $a1, $a3
    subu $a1, $a1, $a3
    subu $a0, $a0, $a2
    subu $a0, $a0, $t9
    or $v1, $v1, $v0
.Lnext_bit:
    shift_right_one $a2, $a3
    srl $v0, $v0, 1
    bnez $v0, .Lsubtract
    nop
    jr $ra
    xor $v0, $v0, $v0

# Unsigned division by the word in a3. Divide the high word first. While
# a high remainder is left, estimate from below with a shifted divisor
# and subtract the product. t2:t0 collects the quotient.
.globl divide_by_word
divide_by_word:
    divide_words $a0, $a3
    mflo $t2
    mfhi $a0
    xor $t0, $t0, $t0
.Lestimate:
    beqz $a0, .Llow_word
    nop
    addu $v1, $a1, $zero
    addu $v0, $a0, $zero
    addu $t1, $a3, $zero
.Lshift:
    shift_right_one $v0, $v1
    bnez $v0, .Lshift
    srl $t1, $t1, 1
    addiu $t1, $t1, 1
    divide_words $v1, $t1
    mflo $v1
    xor $v0, $v0, $v0
    addu $t0, $t0, $v1
    sltu $t9, $t0, $v1
    addu $t2, $t2, $v0
    addu $t2, $t2, $t9
    nop
    multu $v1, $a3
    mflo $v1
    mfhi $v0
    sltu $t9, $a1, $v1
    subu $a1, $a1, $v1
    subu $a0, $a0, $v0
    j .Lestimate
    subu $a0, $a0, $t9
.Llow_word:
    divide_words $a1, $a3
    mflo $v1
    mfhi $t1
    xor $v0, $v0, $v0
    addu $v1, $v1, $t0
    sltu $t9, $v1, $t0
    addu $v0, $v0, $t2
    jr $ra
    addu $v0, $v0, $t9

.balign 16
# Signed quotient. Equal signs continue in the unsigned entry.
.globl __divdi3
__divdi3:
    lui $t0, 0x8000
    addu $v1, $a0, $zero
    xor $v1, $v1, $a2
    absolute $a0, $a1
    absolute $a2, $a3
    and $v1, $v1, $t0
    beqz $v1, __udivdi3
    nop
    bnez $a2, 1f
    nop
    call_private divide_by_word
    j 2f
    addu $ra, $t5, $zero
1:
    call_private divide_by_wide
    addu $ra, $t5, $zero
2:
    negate $v0, $v1, $a3, $t9
    jr $ra
    addu $v0, $v0, $t9

.balign 16
# Signed remainder. It takes the sign of the dividend.
.globl __moddi3
__moddi3:
    lui $t0, 0x8000
    addu $v1, $a0, $zero
    absolute $a0, $a1
    absolute $a2, $a3
    and $v1, $v1, $t0
    beqz $v1, __umoddi3
    nop
    bnez $a2, 1f
    nop
    call_private divide_by_word
    addu $ra, $t5, $zero
    addu $v1, $t1, $zero
    j 2f
    xor $v0, $v0, $v0
1:
    call_private divide_by_wide
    addu $ra, $t5, $zero
    addu $v1, $a1, $zero
    addu $v0, $a0, $zero
2:
    negate $v0, $v1, $a3, $t9
    jr $ra
    addu $v0, $v0, $t9

.balign 16
.globl __udivdi3
__udivdi3:
    bnez $a2, 1f
    nop
    j divide_by_word
    nop
1:
    j divide_by_wide
    nop

.balign 16
.globl __umoddi3
__umoddi3:
    bnez $a2, 1f
    nop
    call_private divide_by_word
    addu $ra, $t5, $zero
    addu $v1, $t1, $zero
    jr $ra
    xor $v0, $v0, $v0
1:
    call_private divide_by_wide
    addu $ra, $t5, $zero
    addu $v1, $a1, $zero
    jr $ra
    addu $v0, $a0, $zero
