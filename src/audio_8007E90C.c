#include "audio_track_setup.h"

void func_8007E90C(SequenceTrack *track, TrackEntry *entry, TrackParams *params)
{
    unsigned flags;

    track->bit7 = 1;
    track->bit3 = 0;
    track->bit2 = 0;
    track->bit1 = 0;
    track->bit0 = 1;
    track->kind = entry->header->kind;
    track->driver = 1;
    track->field11 = 0;
    track->factor = entry->header->factor;
    track->field20 = 0;
    track->field24 = 0;
    track->position = 0;
    track->cursor = track->data;
    track->field18 = entry->header->fieldE;
    track->field48 = entry->header->length;
    track->mask = entry->header->mask;

    if (!params || !params->flags) flags = 0;
    else flags = params->flags;
    if (flags & 1) track->level = params->level;
    else track->level = entry->header->level;
    if (flags & 2) track->fieldE = params->field5;
    else track->fieldE = entry->header->field7;
    if (flags & 4) track->field4 = params->field6;
    else track->field4 = entry->header->field2;
    if (flags & 8) track->field6 = params->field8;
    else track->field6 = entry->header->field4;
    if (flags & 0x10) {
        if (track->mask & (1U << params->selector)) track->bit6 = 1;
        else track->bit6 = 0;
    } else {
        track->bit6 = 0;
    }
    if (flags & 0x20) track->rate = params->rate;
    else track->rate = entry->header->rate;
    track->step = func_80083CC4(func_80083CBC(), track->factor, track->rate);
    if (flags & 0x40) {
        track->limit = track->position + params->offset;
        track->bit3 = 1;
    } else {
        track->bit3 = 0;
    }
    if (flags & 0x80) track->bit2 = 1;
    else track->bit2 = 0;
    if (flags & 0x100) track->fieldC = params->fieldB;
    else track->fieldC = entry->header->field1;
}
