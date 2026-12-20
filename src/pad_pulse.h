#ifndef MKMSZ_PAD_PULSE_H
#define MKMSZ_PAD_PULSE_H
#include "actors.h"

/* These values are separate linker symbols. The worker zero-extends the
 * two wait lengths but compares its duration and intervals as signed. */
extern int field_8009A5A4;
extern short field_802C1118, field_802C19F8;
extern u16 field_800EEB88, field_800BF310, field_802909E4, field_800C1330;
extern short field_802C0FF8, field_802E7228;

#define PULSE_ACTIVE       field_8009A5A4
#define PULSE_PRIORITY     field_802C1118
#define PULSE_REMAINING    field_802C19F8
#define PULSE_ON_TICKS     field_800EEB88
#define PULSE_OFF_TICKS    field_800BF310
#define PULSE_ON_STEP      field_802909E4
#define PULSE_OFF_STEP     field_800C1330
#define PULSE_ON_INTERVAL  field_802C0FF8
#define PULSE_OFF_INTERVAL field_802E7228
enum { PULSE_PROCESS = 0x500 };

extern void pad_schedule_pulses(short priority, short duration, short on_ticks, short off_ticks,
                          u16 on_step, u16 off_step, u16 on_interval, u16 off_interval);
#endif
