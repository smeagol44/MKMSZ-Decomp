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

#endif
