#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"

extern StageSound fire_802F1908;
extern signed char func_800650EC(int);
extern int stage_id;

/* The alternate Fire route reads a signed -1. Its word is part of
 * the preceding wall data. Keep the address calculation in o32. */
#define FIRE_SOUND() do { \
    if (stage_id == 5) { \
        int pos = *(int *)((u32)field_800C2568 + (u32)*floors * sizeof(RecordB8)); \
        int player = player_actor->x >> 8; \
        int d = (u32)pos - (u32)player; \
        if (d < 0) d = (u32)player - (u32)pos; \
        d >>= 6; \
        if (d > 127) d = 127; \
        d = 127 - d; \
        fire_802F1908.params.field5 = func_800650EC(pos); \
        fire_802F1908.params.field4 = d; \
        wess_queue_tag_update(0x13 + slot, &fire_802F1908); \
    } \
} while (0)

void func_8003A990(void)
{
    Controller *c = g_current_controller;
    Controller *target = (Controller *)c->arg0;
    register int lo __asm__("$22") = (int)c->records;
    register int hi __asm__("$19") = c->args[0];
    register int step __asm__("$21") = c->args[1];
    int *flag = (int *)c->args[2];
    short slot = c->args[3];
    register short *floors __asm__("$20") = (short *)target->args[2];

    while ((int)target->records < hi) {
        FIRE_SOUND();
        target->records = (struct Pickup *)((u32)target->records + step);
        controller_wait(2);
    }
    while ((int)target->records > lo) {
        FIRE_SOUND();
        target->records = (struct Pickup *)((u32)target->records - step);
        controller_wait(2);
    }
    if (stage_id == 5) {
        fire_802F1908.params.field4 = 0;
        wess_queue_tag_update(0x13 + slot, &fire_802F1908);
    }
    *flag = 0;
    controller_exit_current();
}
