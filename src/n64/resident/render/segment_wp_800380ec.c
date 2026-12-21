#include "actors.h"
#include "scene_playback.h"

extern Controller *g_current_controller;
extern void controller_exit_current(void);
extern void controller_wait(int ticks);

void scene_play_frames_loop(void)
{
    volatile int target_id;
    volatile int count;
    volatile int i;
    int *src;
    ScenePlayback *target;
    target_id = g_current_controller->args[6];
    count = field_80111FF8[target_id].frame_count;
    if (count < 2) controller_exit_current();
    for (;;) {
        for (i = 1; i < count; i++) {
            src = field_80111FF8[target_id].frames + i * SCENE_FRAME_WORDS;
            target = &field_80111FF8[target_id];
            target->transform[0] = *src++;
            target->transform[1] = *src++;
            target->transform[2] = *src++;
            target->transform[3] = *src++;
            target->transform[4] = *src++;
            target->transform[5] = *src++;
            target->transform[6] = *src;
            target->transform[7] = src[1];
            controller_wait(2);
        }
    }
}
