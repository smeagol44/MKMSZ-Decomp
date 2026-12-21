#include "track_params.h"

extern void wess_play_event_with_params(int id, int arg);

/* The IDO sequence launcher takes the address as an o32 argument word.
 * Only flagged fields are read during track setup. */
void audio_play_with_pan(int id, int level, int pan)
{
    TrackParams params;
    params.flags = TRACK_PARAM_LEVEL | TRACK_PARAM_PAN;
    params.level = level;
    params.pan = pan;
    wess_play_event_with_params(id, (int)&params);
}

void audio_play_with_pan_control(int id, int level, int pan)
{
    TrackParams params;
    params.flags = TRACK_PARAM_LEVEL | TRACK_PARAM_PAN | TRACK_PARAM_CONTROL15;
    params.level = level;
    params.pan = pan;
    params.control15 = 0x7F;
    wess_play_event_with_params(id, (int)&params);
}
