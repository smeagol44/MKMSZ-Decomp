#include "scene_playback.h"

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
