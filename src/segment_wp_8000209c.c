#include "pad_pulse.h"
#include "pad_query.h"

extern byte field_802C1888[];
extern void func_8008D160(void *), func_8008CFD0(void *);
extern void controller_wait(int ticks);
extern void controller_exit_current(void);

void pad_run_pulses(void)
{
    short on_count = 0;
    short off_count = 0;

    /* Both waits subtract from the same signed duration. The off wait
     * still runs if the on wait alone used the remaining duration. */
    while (PULSE_REMAINING > 0) {
        func_8008D160(field_802C1888);
        PULSE_ACTIVE = 1;
        controller_wait(PULSE_ON_TICKS);
        PULSE_REMAINING -= PULSE_ON_TICKS;
        if (++on_count >= PULSE_ON_INTERVAL) {
            on_count = 0;
            PULSE_ON_TICKS += PULSE_ON_STEP;
        }
        func_8008CFD0(field_802C1888);
        PULSE_ACTIVE = 0;
        controller_wait(PULSE_OFF_TICKS);
        PULSE_REMAINING -= PULSE_OFF_TICKS;
        if (++off_count >= PULSE_OFF_INTERVAL) {
            off_count = 0;
            PULSE_OFF_TICKS += PULSE_OFF_STEP;
        }
    }
    PULSE_PRIORITY = -1;
    func_8008D2F0(&field_802E72A8, field_802C1888, 0);
    func_8008CFD0(field_802C1888);
    controller_exit_current();
}
