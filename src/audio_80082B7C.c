#include "track_params.h"

void func_80082B7C(SequenceTrack *track, TrackParams *params)
{
    unsigned flags;

    track->bit3 = 0;
    track->bit2 = 0;
    if (!params || !params->flags) return;
    flags = params->flags;
    if (flags & 0x1) {
        track->level = params->level;
        func_80082B38(track, params->level, func_80082A88);
        if (!(flags &= ~0x1)) return;
    }
    if (flags & 0x2) {
        track->fieldE = params->field5;
        func_80082B38(track, params->field5, func_80082AE0);
        if (!(flags &= ~0x2)) return;
    }
    if (flags & 0x4) {
        track->field4 = params->field6;
        func_80082B38(track, params->field6, func_800829C0);
        if (!(flags &= ~0x4)) return;
    }
    if (flags & 0x8) {
        track->field6 = params->field8;
        func_80082B38(track, params->field8, func_80082A24);
        if (!(flags &= ~0x8)) return;
    }
    if (flags & 0x10) {
        if (track->mask & (1U << params->selector)) {
            track->bit6 = 1;
            field_800A7FD0[track->driver]->pause(track);
        } else {
            track->bit6 = 0;
        }
        if (!(flags &= ~0x10)) return;
    }
    if (flags & 0x20) {
        track->rate = params->rate;
        track->step = func_80083CC4(func_80083CBC(), track->factor, track->rate);
        if (!(flags &= ~0x20)) return;
    }
    if (flags & 0x40) {
        track->limit = track->position + params->offset;
        track->bit3 = 1;
        if (!(flags &= ~0x40)) return;
    }
    if (flags & 0x80) track->bit2 = 1;
}
