/* Reading, remapping and polling the control pads. */
#include "actors.h"
#include "pad_query.h"
#include "pad_pulse.h"
#include "pad_motor.h"
#include "action_calls.h"

extern byte controller_pak[];
extern void controller_wait(int ticks);
extern void controller_exit_current(void);
typedef struct {
    u16 button;
    signed char stick_x;
    signed char stick_y;
    byte errnum;
} ContPad;
typedef struct {
    u16 mask;
    u16 bits;
} ButtonMap;
extern ContPad D_802C1950[4];
extern ButtonMap field_8009A5A8[];
extern int osRecvMesg(void *, void *, int);
extern void osContGetReadData(void *);
extern int field_8009A5A0;
extern int field_802909D8;
/* Errors 4 and 8 retain the previous input. Only horizontal movement
 * affects the high-speed flag. GCC 2.7.2 recomputes the buffer address
 * with an inline function. Use a bare block in each frame because a
 * do-while wrapper changes scheduling too. Supply a plain pad lvalue. */
#define TRANSLATE_PAD(pad) {                                         \
    int i;                                                           \
    int mapped_buttons;                                              \
    if (((pad).errnum != 8) & ((pad).errnum != 4)) {                 \
        field_802909D8 = 0;                                          \
        mapped_buttons = 0;                                          \
        if ((pad).stick_x > 60) {                                    \
            field_802909D8 = 1;                                      \
            (pad).button |= 0x100;                                   \
        } else if ((pad).stick_x > 20) {                             \
            (pad).button |= 0x100;                                   \
        } else if ((pad).stick_x < -60) {                            \
            field_802909D8 = 1;                                      \
            (pad).button |= 0x200;                                   \
        } else if ((pad).stick_x < -20) {                            \
            (pad).button |= 0x200;                                   \
        }                                                            \
        if ((pad).stick_y > 20) {                                    \
            (pad).button |= 0x800;                                   \
        } else if ((pad).stick_y < -20) {                            \
            (pad).button |= 0x400;                                   \
        }                                                            \
        for (i = 0; i < 14; i++) {                                   \
            if (field_8009A5A8[i].mask & (pad).button)               \
                mapped_buttons |= field_8009A5A8[i].bits;            \
        }                                                            \
        field_8009A5A0 = mapped_buttons;                             \
    }                                                                \
}

int pad_read_mapped_buttons(void)
{
    osRecvMesg(&pad_queue, 0, 1);
    osContGetReadData(D_802C1950);
    TRANSLATE_PAD(D_802C1950[0]);
    return field_8009A5A0;
}

int pad_poll_mapped_buttons(void)
{
    if (osRecvMesg(&pad_queue, 0, 0) == -1)
        return field_8009A5A0;
    osContGetReadData(D_802C1950);
    osContStartReadData(&pad_queue);
    TRANSLATE_PAD(D_802C1950[0]);
    return field_8009A5A0;
}

void pad_run_pulses(void)
{
    short on_count = 0;
    short off_count = 0;

    /* Both waits subtract from the same signed duration. The off wait
     * still runs if the on wait alone used the remaining duration. */
    while (PULSE_REMAINING > 0) {
        osMotorStart(&field_802C1888);
        PULSE_ACTIVE = 1;
        controller_wait(PULSE_ON_TICKS);
        PULSE_REMAINING -= PULSE_ON_TICKS;
        if (++on_count >= PULSE_ON_INTERVAL) {
            on_count = 0;
            PULSE_ON_TICKS += PULSE_ON_STEP;
        }
        osMotorStop(&field_802C1888);
        PULSE_ACTIVE = 0;
        controller_wait(PULSE_OFF_TICKS);
        PULSE_REMAINING -= PULSE_OFF_TICKS;
        if (++off_count >= PULSE_OFF_INTERVAL) {
            off_count = 0;
            PULSE_OFF_TICKS += PULSE_OFF_STEP;
        }
    }
    PULSE_PRIORITY = -1;
    osMotorInit(&pad_queue, &field_802C1888, 0);
    osMotorStop(&field_802C1888);
    controller_exit_current();
}

u16 pad_remap_buttons(u16 mask, u16 *table)
{
    u16 result = 0;
    short i;
    for (i = 0; i < 16; i++) {
        if (mask & 1)
            result |= table[i];
        mask >>= 1;
    }
    return result;
}

int pad_check_card_flag_clear(void)
{
    switch (pad_query_card_flag_clear(controller_pak)) {
    case 0:
        return 0;
    case 1:
        return 1;
    }
}
