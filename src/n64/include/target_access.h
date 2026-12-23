#ifndef MKMSZ_TARGET_ACCESS_H
#define MKMSZ_TARGET_ACCESS_H

/* N64 only. A failed allocation can supply a zero base. Form the guest
 * address in unsigned arithmetic, then attempt the access even in that
 * case. This does not promise backing storage or define portable behavior.
 * See docs/campaigns/omega/12/omega12-low-access.md for the per-site verification requirement.
 * Use pointer typedefs or unqualified pointer types so the slot is volatile. */
#define TARGET_AT(type, base, offset) \
    (*(type volatile *)((unsigned)(base) + (unsigned)(offset)))

/* GCC 2.7.2 will not schedule a volatile store into a delay slot. This
 * form is reserved for individually verified stores in those slots.
 * The linked instruction and both allocator outcomes must be rechecked
 * before accepting any change of toolchain, target or caller. */
#define TARGET_DELAY_SLOT_AT(type, base, offset) \
    (*(type *)((unsigned)(base) + (unsigned)(offset)))

/* A whole record at a guest address that can be zero. Use it for every
 * member access that follows an unchecked allocation, so that no access
 * is an ordinary member of a pointer the source treats as valid. The
 * accesses keep the scheduling of member accesses and are not volatile:
 * the linked words, not the language, show that each one is issued.
 * Each use needs a probe that lists the instructions reached from a zero
 * base. A host must supply guest memory here or stop.
 * See docs/campaigns/omega/15/omega15.md. */
#define TARGET_RECORD(type, base) ((type *)(unsigned)(base))

/* The count of a variable shift whose operand is not proven below 32.
 * The R4300 shift instructions use the low five bits of the register.
 * Both pinned compilers issue the bare instruction for a bare shift and
 * add an ANDI for a masked count, so the matching build passes the count
 * through and relies on the instruction, which the linked words show.
 * Every other compiler gets the same result from defined C. Only the
 * pinned toolchain commands in tools/native.py define the switch.
 * See docs/campaigns/omega/17/omega17-audio.md. */
#ifdef TARGET_BARE_SHIFTS
#define TARGET_SHIFT_COUNT(count) (count)
#else
#define TARGET_SHIFT_COUNT(count) ((count) & 31)
#endif

#endif
