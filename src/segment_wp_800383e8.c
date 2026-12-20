#include "scene_playback.h"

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
