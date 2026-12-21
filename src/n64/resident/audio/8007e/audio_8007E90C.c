#include "audio_track_setup.h"

void wess_initialize_track(SequenceTrack *track, TrackEntry *entry, TrackParams *params)
{
    unsigned flags;

    track->active = 1;
    track->hasLimit = 0;
    track->loop = 0;
    track->skipAdvance = 0;
    track->releaseOnKeyUp = 1;
    track->kind = entry->header->kind;
    track->driver = WESS_DRIVER_N64;
    track->voiceCount = 0;
    track->pulsesPerBeat = entry->header->pulsesPerBeat;
    track->fraction = 0;
    track->elapsed = 0;
    track->position = 0;
    track->stackTop = track->returnStack;
    track->labelCount = entry->header->labelCount;
    track->streamLength = entry->header->length;
    track->mask = entry->header->mask;

    if (!params || !params->flags) flags = 0;
    else flags = params->flags;
    if (flags & TRACK_PARAM_LEVEL) track->level = params->level;
    else track->level = entry->header->level;
    if (flags & TRACK_PARAM_PAN) track->pan = params->pan;
    else track->pan = entry->header->pan;
    if (flags & TRACK_PARAM_PATCH) track->patch = params->patch;
    else track->patch = entry->header->patch;
    if (flags & TRACK_PARAM_BEND) track->pitchBend = params->pitchBend;
    else track->pitchBend = entry->header->pitchBend;
    /* Setup requires a valid shift count when this flag is supplied. */
    if (flags & TRACK_PARAM_SELECTOR) {
        if (track->mask & (1U << params->selector)) track->deferCleanup = 1;
        else track->deferCleanup = 0;
    } else {
        track->deferCleanup = 0;
    }
    if (flags & TRACK_PARAM_TEMPO) track->tempo = params->tempo;
    else track->tempo = entry->header->tempo;
    track->step = wess_compute_track_step(wess_tick_rate(), track->pulsesPerBeat, track->tempo);
    if (flags & TRACK_PARAM_LIMIT) {
        track->limit = track->position + params->offset;
        track->hasLimit = 1;
    } else {
        track->hasLimit = 0;
    }
    if (flags & TRACK_PARAM_LOOP) track->loop = 1;
    else track->loop = 0;
    if (flags & TRACK_PARAM_CONTROL15) track->control15 = params->control15;
    else track->control15 = entry->header->control15;
}
