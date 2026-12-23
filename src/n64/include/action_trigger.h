#ifndef MKMSZ_ACTION_TRIGGER_H
#define MKMSZ_ACTION_TRIGGER_H
#include "actors.h"

/* A zero first mask ends the array. The sequence reader requires an
 * in-bounds sequence within list, including its terminator when used. */
typedef struct TriggerRecord {
    u16 mask0, mask1;
    u32 kind;
    u16 (*test)(void);
    Process entry;
    u16 list[14];
} TriggerRecord;
typedef char check_trigger_record[sizeof(TriggerRecord) == 0x2C ? 1 : -1];

extern void controller_exit_current(void);
extern void input_install_owner_action(u16 mode, Process entry);
extern int combo_match_side_input(u16 who, u16 mask, u16 *seq);
extern u16 combat_frames_since(u16 *timestamp, Actor *unused);
#endif
