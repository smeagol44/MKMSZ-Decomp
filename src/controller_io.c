#include "pad_accessory.h"
#include "pad_pulse.h"
#include "pad_query.h"

/* The status buffer is shared with the four-port query. These two
 * readers check different bytes of its first result. */
extern byte field_802C1970[], field_802C1888[];
extern int osContStartQuery(void *), osRecvMesg(void *, void *, int);
extern int osSendMesg(void *, int, int);
extern void osContGetQuery(void *);
extern void func_8008B220(void *), func_8008CFD0(void *);
extern int func_8008CB60(void *, void *, int);
extern void controller_remove_masked(u16, u16), pad_run_pulses(void);
extern Controller *controller_clone_alloc(int, Process);
extern int field_800A0318;
extern short field_8009AFF6;

void display_request_schedule(void)
{
    osSendMesg(field_802C1970, 4, 1);
}

int pad_query_first_port_ok(void)
{
    osContStartQuery(&field_802E72A8);
    osRecvMesg(&field_802E72A8, 0, 1);
    osContGetQuery(field_800C1150);
    return field_800C1150[0].error == 0;
}

void func_800019C8(void)
{
    func_8008B220(&field_802E72A8);
}

/* The only observed caller supplies a pointer. The query replaces a0
 * before reading it and tests status even when the error byte is set. */
int pad_query_card_flag_clear(void *unused)
{
    osContStartQuery(&field_802E72A8);
    osRecvMesg(&field_802E72A8, 0, 1);
    osContGetQuery(field_800C1150);
    return (field_800C1150[0].status & PAD_CARD_ON) ^ PAD_CARD_ON;
}

/* 8003C5CC tests the first result against 10 and the second against zero. */
int pad_check_pak(void *state) { return func_8008CB60(&field_802E72A8, state, 0); }
int pad_initialize_pulse_device(void *state) { return func_8008D2F0(&field_802E72A8, state, 0); }

void pad_cancel_pulses(void)
{
    if (!field_800A0318) {
        PULSE_ACTIVE = 0;
        return;
    }
    func_8008D2F0(&field_802E72A8, field_802C1888, 0);
    func_8008CFD0(field_802C1888);
    PULSE_ACTIVE = 0;
    PULSE_PRIORITY = -1;
    controller_remove_masked(PULSE_PROCESS, 0xFFFF);
}

/* Cancel the previous process before allocating its replacement.
 * Only a successful allocation publishes the eight halfwords. */
void pad_schedule_pulses(short priority, short duration, short on_ticks, short off_ticks,
                   u16 on_step, u16 off_step, u16 on_interval, u16 off_interval)
{
    if (field_800A0318 && priority >= PULSE_PRIORITY && !field_8009AFF6) {
        controller_remove_masked(PULSE_PROCESS, 0xFFFF);
        if (controller_clone_alloc(PULSE_PROCESS, pad_run_pulses)) {
            PULSE_PRIORITY = priority;
            PULSE_REMAINING = duration;
            PULSE_ON_TICKS = on_ticks;
            PULSE_OFF_TICKS = off_ticks;
            PULSE_ON_STEP = on_step;
            PULSE_OFF_STEP = off_step;
            PULSE_ON_INTERVAL = on_interval;
            PULSE_OFF_INTERVAL = off_interval;
        }
    }
}
