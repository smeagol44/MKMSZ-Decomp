#include "target_access.h"
#include "track_params.h"

void wess_update_track_params(SequenceTrack *track, TrackParams *params)
{
    unsigned char *saved;
    unsigned flags;
    unsigned char command[4];

    if (!params || !params->flags) return;
    flags = params->flags;
    if (flags & TRACK_PARAM_LEVEL) {
        saved = track->command;
        track->command = command;
        command[0] = WESS_LEVEL;
        track->command[1] = params->level;
        field_800A7FD0[track->driver]->setLevel(track);
        track->command = saved;
    }
    if (flags & TRACK_PARAM_PAN) {
        saved = track->command;
        track->command = command;
        command[0] = WESS_PAN;
        track->command[1] = params->pan;
        field_800A7FD0[track->driver]->setPan(track);
        track->command = saved;
    }
    if (flags & TRACK_PARAM_PATCH) track->patch = params->patch;
    if (flags & TRACK_PARAM_BEND) {
        saved = track->command;
        track->command = command;
        command[0] = WESS_PITCH_BEND;
        track->command[1] = params->pitchBend & 0xFF;
        track->command[2] = (params->pitchBend >> 8) & 0xFF;
        field_800A7FD0[track->driver]->setPitchBend(track);
        track->command = saved;
    }
    if (flags & TRACK_PARAM_SELECTOR) {
        if (track->mask & (1U << TARGET_SHIFT_COUNT(params->selector))) track->deferCleanup = 1;
        else track->deferCleanup = 0;
    }
    if (flags & TRACK_PARAM_TEMPO) {
        track->tempo = params->tempo;
        track->step = wess_compute_track_step(wess_tick_rate(), track->pulsesPerBeat, track->tempo);
    }
    if (flags & TRACK_PARAM_LIMIT) {
        track->limit = track->position + params->offset;
        track->hasLimit = 1;
    }
    if (flags & TRACK_PARAM_LOOP) track->loop = 1;
}
