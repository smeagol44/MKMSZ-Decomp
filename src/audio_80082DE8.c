#include "track_params.h"

void func_80082DE8(SequenceTrack *track, TrackParams *params)
{
    unsigned flags;
    if (!params->flags) return;
    flags = params->flags;
    if (flags & 0x1) {
        params->level = track->level;
        if (!(flags &= ~0x1)) return;
    }
    if (flags & 0x2) {
        params->field5 = track->fieldE;
        if (!(flags &= ~0x2)) return;
    }
    if (flags & 0x4) {
        params->field6 = track->field4;
        if (!(flags &= ~0x4)) return;
    }
    if (flags & 0x8) {
        params->field8 = track->field6;
        if (!(flags &= ~0x8)) return;
    }
    if (flags & 0x10) {
        params->selector = track->mask;
        if (!(flags &= ~0x10)) return;
    }
    if (flags & 0x20) {
        params->rate = track->rate;
        if (!(flags &= ~0x20)) return;
    }
    if (flags & 0x40) {
        if (!track->bit3) params->flags &= ~0x40;
        else params->offset = track->limit - track->position;
        if (!(flags &= ~0x40)) return;
    }
    if ((flags & 0x80) && !track->bit2) params->flags &= ~0x80;
}
