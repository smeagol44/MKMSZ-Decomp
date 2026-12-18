#include "track_params.h"

void func_80080ADC(SequenceTrack *track, TrackParams *params)
{
    unsigned char *saved;
    unsigned flags;
    unsigned char command[3];

    if (!params || !params->flags) return;
    flags = params->flags;
    if (flags & 1) {
        saved = track->command;
        track->command = command;
        track->command[0] = 12;
        track->command[1] = params->level;
        field_800A7FD0[track->driver]->update(track);
        track->command = saved;
    }
    if (flags & 2) {
        saved = track->command;
        track->command = command;
        track->command[0] = 13;
        track->command[1] = params->field5;
        field_800A7FD0[track->driver]->command13(track);
        track->command = saved;
    }
    if (flags & 4) track->field4 = params->field6;
    if (flags & 8) {
        saved = track->command;
        track->command = command;
        track->command[0] = 9;
        track->command[1] = params->field8 & 0xFF;
        track->command[2] = (params->field8 >> 8) & 0xFF;
        field_800A7FD0[track->driver]->command9(track);
        track->command = saved;
    }
    if (flags & 0x10) {
        if (track->mask & (1U << params->selector)) track->bit6 = 1;
        else track->bit6 = 0;
    }
    if (flags & 0x20) {
        track->rate = params->rate;
        track->step = func_80083CC4(func_80083CBC(), track->factor, track->rate);
    }
    if (flags & 0x40) {
        track->limit = track->position + params->offset;
        track->bit3 = 1;
    }
    if (flags & 0x80) track->bit2 = 1;
}
