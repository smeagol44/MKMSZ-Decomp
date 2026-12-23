#include "track_params.h"

void wess_read_track_params(SequenceTrack *track, TrackParams *params)
{
    unsigned flags;
    if (!params->flags) return;
    flags = params->flags;
    if (flags & TRACK_PARAM_LEVEL) {
        params->level = track->level;
        if (!(flags &= ~TRACK_PARAM_LEVEL)) return;
    }
    if (flags & TRACK_PARAM_PAN) {
        params->pan = track->pan;
        if (!(flags &= ~TRACK_PARAM_PAN)) return;
    }
    if (flags & TRACK_PARAM_PATCH) {
        params->patch = track->patch;
        if (!(flags &= ~TRACK_PARAM_PATCH)) return;
    }
    if (flags & TRACK_PARAM_BEND) {
        params->pitchBend = track->pitchBend;
        if (!(flags &= ~TRACK_PARAM_BEND)) return;
    }
    if (flags & TRACK_PARAM_SELECTOR) {
        params->selector = track->mask;
        if (!(flags &= ~TRACK_PARAM_SELECTOR)) return;
    }
    if (flags & TRACK_PARAM_TEMPO) {
        params->tempo = track->tempo;
        if (!(flags &= ~TRACK_PARAM_TEMPO)) return;
    }
    if (flags & TRACK_PARAM_LIMIT) {
        if (!track->hasLimit) params->flags &= ~TRACK_PARAM_LIMIT;
        else params->offset = track->limit - track->position;
        if (!(flags &= ~TRACK_PARAM_LIMIT)) return;
    }
    if ((flags & TRACK_PARAM_LOOP) && !track->loop) params->flags &= ~TRACK_PARAM_LOOP;
}
