#include "audio_events.h"
#include "audio_message.h"

extern unsigned wess_handle_position(int);

unsigned wess_reset_handle_position(int handle)
{
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (!wess_bank_loaded()) return 0;
    wess_enter_critical();
    slot = wess_find_reserved_slot(handle);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != WESS_NO_TRACK) {
                track = sequence_state->tracks + *index;
                field_800A7FD0[track->driver]->muteVoices(track);
                track->fraction = 0;
                track->position = 0;
                track->command = wess_decode_delta(track->stream, &track->delta);
                if (!--tracks) break;
            }
            index++;
        }
    }
    wess_leave_critical();
    return 0;
}

/* Relative seek starts from the current command. On a taken branch
 * this scan also publishes the resulting command through out. */
unsigned wess_seek_from_current(SequenceTrack *track, unsigned target, unsigned char **out)
{
    unsigned position;
    unsigned char *cursor;
    unsigned delta;
    int op;
    int reached;
    unsigned frame; /* Preserve the 0x60 frame and delta at sp+0x54. */

    position = track->position + (track->fraction >> 16);
    delta = track->delta;
    cursor = track->command;
    for (;;) {
        position += delta;
        if (position >= target) {
            reached = 1;
            break;
        }
        op = *track->command;
        if (op == WESS_END_TRACK) {
            reached = 0;
            break;
        }
        /* Consume notes without playing them. */
        if (op != WESS_NOTE_ON && op != WESS_NOTE_OFF) {
            if (op >= WESS_PATCH && op < WESS_MARKER) {
                ((TrackDispatch *)field_800A7FD0[track->driver])->commands[op](track);
                track->command += field_800A80A0[op];
                cursor = track->command;
                track->command = wess_decode_delta(track->command, &delta);
            } else if (op >= WESS_MARKER && op < WESS_COMMAND_COUNT) {
                field_800A813C[op - WESS_MARKER](track);
                if (!track->skipAdvance) {
                    track->command += field_800A80A0[op];
                    cursor = track->command;
                    track->command = wess_decode_delta(track->command, &delta);
                } else {
                    track->skipAdvance = 0;
                    cursor = track->command;
                }
            } else {
                field_800A813C[WESS_END_SEQUENCE - WESS_MARKER](track);
                cursor = track->command;
            }
        } else {
            track->command += field_800A80A0[op];
            cursor = track->command;
            track->command = wess_decode_delta(track->command, &delta);
        }
    }
    if (reached) {
        track->delta = position - target;
        track->fraction = 0;
        track->position = target;
    } else {
        track->delta = 0;
        track->fraction = 0;
        track->position = position;
    }
    *out = cursor;
    return track->position;
}

/* Absolute seek starts at the leading delta. On a taken branch
 * the output cursor still identifies the last decoded delta. */
unsigned wess_seek_from_start(SequenceTrack *track, unsigned target, unsigned char **out)
{
    unsigned position;
    unsigned char *cursor;
    unsigned delta;
    int op;
    int reached;
    unsigned frame; /* Preserve the 0x60 frame and delta at sp+0x54. */

    position = 0;
    delta = 0;
    track->command = track->stream;
    cursor = track->command;
    track->command = wess_decode_delta(cursor, &delta);
    for (;;) {
        position += delta;
        if (position >= target) {
            reached = 1;
            break;
        }
        op = *track->command;
        if (op == WESS_END_TRACK) {
            reached = 0;
            break;
        }
        /* Consume notes without playing them. */
        if (op != WESS_NOTE_ON && op != WESS_NOTE_OFF) {
            if (op >= WESS_PATCH && op < WESS_MARKER) {
                ((TrackDispatch *)field_800A7FD0[track->driver])->commands[op](track);
                track->command += field_800A80A0[op];
                cursor = track->command;
                track->command = wess_decode_delta(track->command, &delta);
            } else if (op >= WESS_MARKER && op < WESS_COMMAND_COUNT) {
                field_800A813C[op - WESS_MARKER](track);
                if (!track->skipAdvance) {
                    track->command += field_800A80A0[op];
                    cursor = track->command;
                    track->command = wess_decode_delta(track->command, &delta);
                } else {
                    track->skipAdvance = 0;
                }
            } else {
                field_800A813C[WESS_END_SEQUENCE - WESS_MARKER](track);
            }
        } else {
            track->command += field_800A80A0[op];
            cursor = track->command;
            track->command = wess_decode_delta(track->command, &delta);
        }
    }
    if (reached) {
        track->delta = position - target;
        track->fraction = 0;
        track->position = target;
    } else {
        track->delta = 0;
        track->fraction = 0;
        track->position = position;
    }
    *out = cursor;
    return track->position;
}

unsigned wess_advance_handle(int handle, unsigned distance)
{
    SequenceSlot *slot;
    int remaining;
    unsigned char *cursor;
    int tracks;
    unsigned frame[2]; /* Keep the output pointer at sp+0x5C. */
    unsigned char *index;
    SequenceTrack *track;

    if (!wess_bank_loaded()) return 0;
    wess_enter_critical();
    slot = wess_find_reserved_slot(handle);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != WESS_NO_TRACK) {
                track = sequence_state->tracks + *index;
                field_800A7FD0[track->driver]->muteVoices(track);
                wess_seek_from_current(track, track->position + distance, &cursor);
                if (!--tracks) break;
            }
            index++;
        }
    }
    wess_leave_critical();
    return wess_handle_position(handle);
}

unsigned wess_seek_handle(int handle, unsigned position)
{
    SequenceSlot *slot;
    int remaining;
    unsigned char *cursor;
    int tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (!wess_bank_loaded()) return 0;
    wess_enter_critical();
    slot = wess_find_reserved_slot(handle);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != WESS_NO_TRACK) {
                track = sequence_state->tracks + *index;
                field_800A7FD0[track->driver]->muteVoices(track);
                wess_seek_from_start(track, position, &cursor);
                if (!--tracks) break;
            }
            index++;
        }
    }
    wess_leave_critical();
    return wess_handle_position(handle);
}

unsigned wess_handle_position(int handle)
{
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;
    unsigned position = 0;

    if (!wess_bank_loaded()) return 0;
    wess_enter_critical();
    slot = wess_find_reserved_slot(handle);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != WESS_NO_TRACK) {
                track = sequence_state->tracks + *index;
                if (track->position > position) position = track->position;
                if (!--tracks) break;
            }
            index++;
        }
    }
    wess_leave_critical();
    return position;
}
