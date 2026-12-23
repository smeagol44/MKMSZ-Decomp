#include "target_access.h"
#include "track_params.h"

void wess_write_track_params(SequenceTrack *track, TrackParams *params)
{
    unsigned flags;

    track->hasLimit = 0;
    track->loop = 0;
    if (!params || !params->flags) return;
    flags = params->flags;
    if (flags & TRACK_PARAM_LEVEL) {
        track->level = params->level;
        wess_with_track_command(track, params->level, wess_apply_level_command);
        if (!(flags &= ~TRACK_PARAM_LEVEL)) return;
    }
    if (flags & TRACK_PARAM_PAN) {
        track->pan = params->pan;
        wess_with_track_command(track, params->pan, wess_apply_pan_command);
        if (!(flags &= ~TRACK_PARAM_PAN)) return;
    }
    if (flags & TRACK_PARAM_PATCH) {
        track->patch = params->patch;
        wess_with_track_command(track, params->patch, wess_apply_patch_command);
        if (!(flags &= ~TRACK_PARAM_PATCH)) return;
    }
    if (flags & TRACK_PARAM_BEND) {
        track->pitchBend = params->pitchBend;
        wess_with_track_command(track, params->pitchBend, wess_apply_bend_command);
        if (!(flags &= ~TRACK_PARAM_BEND)) return;
    }
    if (flags & TRACK_PARAM_SELECTOR) {
        if (track->mask & (1U << TARGET_SHIFT_COUNT(params->selector))) {
            track->deferCleanup = 1;
            field_800A7FD0[track->driver]->muteVoices(track);
        } else track->deferCleanup = 0;
        if (!(flags &= ~TRACK_PARAM_SELECTOR)) return;
    }
    if (flags & TRACK_PARAM_TEMPO) {
        track->tempo = params->tempo;
        track->step = wess_compute_track_step(wess_tick_rate(), track->pulsesPerBeat, track->tempo);
        if (!(flags &= ~TRACK_PARAM_TEMPO)) return;
    }
    if (flags & TRACK_PARAM_LIMIT) {
        track->limit = track->position + params->offset;
        track->hasLimit = 1;
        if (!(flags &= ~TRACK_PARAM_LIMIT)) return;
    }
    if (flags & TRACK_PARAM_LOOP) track->loop = 1;
}
