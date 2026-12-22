#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"

extern StageSound fire_platform_sound;
extern signed char sfx_pan_at_world_x(int);
extern int stage_id;

/* The alternate Fire route reads a signed -1. Its word is part of
 * the preceding wall data. Keep the address calculation in o32. */
#define FIRE_SOUND() { \
    if (stage_id == 5) { \
        int pos = *(int *)((u32)scene_floors + (u32)*floors * sizeof(SceneFloor)); \
        int player = player_actor->x >> 8; \
        int d = (u32)pos - (u32)player; \
        if (d < 0) d = (u32)player - (u32)pos; \
        d >>= 6; \
        if (d > 127) d = 127; \
        d = 127 - d; \
        fire_platform_sound.trigger.pan = sfx_pan_at_world_x(pos); \
        fire_platform_sound.trigger.level = d; \
        wess_queue_tag_update(0x13 + slot, &fire_platform_sound); \
    } \
}

void geometry_offset_increase_decrease(void)
{
    Controller *c = g_current_controller;
    Controller *target = (Controller *)c->arg0;
    int lo = (int)c->records;
    int hi = c->args[0];
    int step = c->args[1];
    int *flag = (int *)c->args[2];
    short slot = c->args[3];
    short *floors = (short *)target->args[2];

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
        fire_platform_sound.trigger.level = 0;
        wess_queue_tag_update(0x13 + slot, &fire_platform_sound);
    }
    *flag = 0;
    controller_exit_current();
}
