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

int scene_advance_frame(int target_id)
{
    ScenePlayback *base, *target;
    int i, off;
    int *src, *dst;

    base = field_80111FF8;
    off = target_id * sizeof(ScenePlayback);
    target = (ScenePlayback *)((unsigned)off + (unsigned)base);
    i = target->frame_index;
    i++;
    if (i >= target->frame_count) i = 1;
    target->frame_index = i;
    src = target->frames + i * SCENE_FRAME_WORDS;
    dst = target->transform;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    return i;
}

int scene_advance_from_source(int target_id, int source_id)
{
    ScenePlayback *base, *target, *source;
    int i;
    int *src, *dst;

    base = field_80111FF8;
    target = (ScenePlayback *)((unsigned)(target_id * sizeof(ScenePlayback)) + (unsigned)base);
    i = target->frame_index;
    source = (ScenePlayback *)((unsigned)(source_id * sizeof(ScenePlayback)) + (unsigned)base);
    i++;
    if (i >= source->frame_count) i = 1;
    target->frame_index = i;
    src = source->frames + i * SCENE_FRAME_WORDS;
    dst = target->transform;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    /* Transfer displacement from the source's frame 1 to this origin. */
    if (target_id != source_id) {
        *dst++ = *src++ - (source->frames[FIRST_FRAME_X] - target->origin_x);
        *dst++ = *src - (source->frames[FIRST_FRAME_Y] - target->origin_y);
        *dst = src[1] - (source->frames[FIRST_FRAME_Z] - target->origin_z);
    } else {
        *dst++ = *src++;
        *dst++ = *src;
        *dst = src[1];
    }
    return i;
}

int scene_reverse_frame(int target_id)
{
    ScenePlayback *base, *target;
    int i, off;
    int *src, *dst;

    base = field_80111FF8;
    off = target_id * sizeof(ScenePlayback);
    target = (ScenePlayback *)((unsigned)off + (unsigned)base);
    i = target->frame_index;
    i--;
    if (i <= 0) i = target->frame_count - 1;
    target->frame_index = i;
    src = target->frames + i * SCENE_FRAME_WORDS;
    dst = target->transform;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    return i;
}

int scene_reverse_from_source(int target_id, int source_id)
{
    ScenePlayback *base, *target, *source;
    int i;
    int *src, *dst;

    base = field_80111FF8;
    target = (ScenePlayback *)((unsigned)(target_id * sizeof(ScenePlayback)) + (unsigned)base);
    i = target->frame_index;
    i--;
    if (i <= 0)
        i = ((ScenePlayback *)((unsigned)(source_id * sizeof(ScenePlayback)) + (unsigned)base))->frame_count - 1;
    source = (ScenePlayback *)((unsigned)(source_id * sizeof(ScenePlayback)) + (unsigned)base);
    target->frame_index = i;
    src = source->frames + i * SCENE_FRAME_WORDS;
    dst = target->transform;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    *dst++ = *src++;
    /* Transfer displacement from the source's frame 1 to this origin. */
    if (target_id != source_id) {
        *dst++ = *src++ - (source->frames[FIRST_FRAME_X] - target->origin_x);
        *dst++ = *src - (source->frames[FIRST_FRAME_Y] - target->origin_y);
        *dst = src[1] - (source->frames[FIRST_FRAME_Z] - target->origin_z);
    } else {
        *dst++ = *src++;
        *dst++ = *src;
        *dst = src[1];
    }
    return i;
}
