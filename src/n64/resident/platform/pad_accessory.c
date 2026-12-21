#include "pad_accessory.h"
#include "pad_motor.h"
#include "save_io.h"

extern u32 arena_next_payload_peek(void);
extern int field_800A0318;

/* The pinned target uses SP itself, first in the controller's stack
 * and then in arena scratch space. Capture SP at each boundary. Keep
 * the adjusted top in t0 until the handoff and order memory across it.
 * Only the two verified wrappers below may run on this stack. Their
 * 0x18-byte frames leave the parked pointer at entry SP + 8 untouched.
 * See docs/campaigns/omega/11/omega11-process.md before changing either callee. */
#define BORROW_STACK() {                                           \
    __asm__ __volatile__("" : "=r"(sp));                               \
    scratch = top;                                                 \
    *(volatile u32 *)scratch = sp;                                 \
    scratch -= 8;                                                  \
    __asm__ __volatile__("" : "=r"(scratch) : "0"(scratch));            \
    sp = scratch;                                                  \
    __asm__ __volatile__("" : : "r"(sp) : "memory");                   \
}

#define RESTORE_STACK() {                                          \
    __asm__ __volatile__("" : "=r"(sp) : : "memory");                  \
    sp += 8;                                                       \
    sp = *(volatile u32 *)sp;                                      \
    __asm__ __volatile__("" : : "r"(sp) : "memory");                   \
}

int pad_probe_accessory(void)
{
    /* This is a peek, with no reservation or capacity check. */
    volatile u32 top = arena_next_payload_peek() + 0x2000;
    register u32 sp __asm__("$29");
    register u32 scratch __asm__("$8");
    int status;

    BORROW_STACK();
    field_800A0318 = 0;
    D_800A0314 = 0;
    status = pad_check_pak(field_801AE688);
    RESTORE_STACK();

    if (status == 10) {
        int pulse_status;

        BORROW_STACK();
        pulse_status = pad_initialize_pulse_device(&field_802C1888);
        RESTORE_STACK();
        if (!pulse_status) {
            field_800A0318 = 1;
            return 1;
        }
    }
    switch (status) {
    case 0:
        D_800A0314 = 1;
        return 0;
    case 2:
        return pad_probe_accessory();
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}
