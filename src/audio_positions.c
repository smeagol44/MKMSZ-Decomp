#include "audio_events.h"
#include "audio_message.h"

extern unsigned func_800828F0(int);

unsigned func_80082090(int id)
{
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (!func_8007DD88()) return 0;
    func_80083C3C();
    slot = func_80081760(id);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != 0xFF) {
                track = sequence_state->tracks + *index;
                field_800A7FD0[track->driver]->pause(track);
                track->field20 = 0;
                track->position = 0;
                track->command = func_80084860(track->field30, &track->delta);
                if (!--tracks) break;
            }
            index++;
        }
    }
    func_80083C7C();
    return 0;
}

/* Relative seek starts from the current command. On a taken branch
 * this scan also publishes the resulting command through out. */
unsigned func_800821D0(SequenceTrack *track, unsigned target, unsigned char **out)
{
    unsigned position;
    unsigned char *cursor;
    unsigned delta;
    int op;
    int reached;
    unsigned frame; /* Preserve the 0x60 frame and delta at sp+0x54. */

    position = track->position + (track->field20 >> 16);
    delta = track->delta;
    cursor = track->command;
    for (;;) {
        position += delta;
        if (position >= target) {
            reached = 1;
            break;
        }
        op = *track->command;
        if (op == 34) {
            reached = 0;
            break;
        }
        /* Consume notes without playing them. */
        if (op != 17 && op != 18) {
            if (op >= 7 && op < 19) {
                ((TrackDispatch *)field_800A7FD0[track->driver])->commands[op](track);
                track->command += field_800A80A0[op];
                cursor = track->command;
                track->command = func_80084860(track->command, &delta);
            } else if (op >= 19 && op < 36) {
                field_800A813C[op - 19](track);
                if (!track->bit1) {
                    track->command += field_800A80A0[op];
                    cursor = track->command;
                    track->command = func_80084860(track->command, &delta);
                } else {
                    track->bit1 = 0;
                    cursor = track->command;
                }
            } else {
                field_800A813C[29 - 19](track);
                cursor = track->command;
            }
        } else {
            track->command += field_800A80A0[op];
            cursor = track->command;
            track->command = func_80084860(track->command, &delta);
        }
    }
    if (reached) {
        track->delta = position - target;
        track->field20 = 0;
        track->position = target;
    } else {
        track->delta = 0;
        track->field20 = 0;
        track->position = position;
    }
    *out = cursor;
    return track->position;
}

/* Absolute seek starts at the leading delta. On a taken branch
 * the output cursor still identifies the last decoded delta. */
unsigned func_80082404(SequenceTrack *track, unsigned target, unsigned char **out)
{
    unsigned position;
    unsigned char *cursor;
    unsigned delta;
    int op;
    int reached;
    unsigned frame; /* Preserve the 0x60 frame and delta at sp+0x54. */

    position = 0;
    delta = 0;
    track->command = track->field30;
    cursor = track->command;
    track->command = func_80084860(cursor, &delta);
    for (;;) {
        position += delta;
        if (position >= target) {
            reached = 1;
            break;
        }
        op = *track->command;
        if (op == 34) {
            reached = 0;
            break;
        }
        /* Consume notes without playing them. */
        if (op != 17 && op != 18) {
            if (op >= 7 && op < 19) {
                ((TrackDispatch *)field_800A7FD0[track->driver])->commands[op](track);
                track->command += field_800A80A0[op];
                cursor = track->command;
                track->command = func_80084860(track->command, &delta);
            } else if (op >= 19 && op < 36) {
                field_800A813C[op - 19](track);
                if (!track->bit1) {
                    track->command += field_800A80A0[op];
                    cursor = track->command;
                    track->command = func_80084860(track->command, &delta);
                } else {
                    track->bit1 = 0;
                }
            } else {
                field_800A813C[29 - 19](track);
            }
        } else {
            track->command += field_800A80A0[op];
            cursor = track->command;
            track->command = func_80084860(track->command, &delta);
        }
    }
    if (reached) {
        track->delta = position - target;
        track->field20 = 0;
        track->position = target;
    } else {
        track->delta = 0;
        track->field20 = 0;
        track->position = position;
    }
    *out = cursor;
    return track->position;
}

unsigned func_80082638(int id, unsigned distance)
{
    SequenceSlot *slot;
    int remaining;
    unsigned char *cursor;
    int tracks;
    unsigned frame[2]; /* Keep the output pointer at sp+0x5C. */
    unsigned char *index;
    SequenceTrack *track;

    if (!func_8007DD88()) return 0;
    func_80083C3C();
    slot = func_80081760(id);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != 0xFF) {
                track = sequence_state->tracks + *index;
                field_800A7FD0[track->driver]->pause(track);
                func_800821D0(track, track->position + distance, &cursor);
                if (!--tracks) break;
            }
            index++;
        }
    }
    func_80083C7C();
    return func_800828F0(id);
}

unsigned func_80082798(int id, unsigned position)
{
    SequenceSlot *slot;
    int remaining;
    unsigned char *cursor;
    int tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (!func_8007DD88()) return 0;
    func_80083C3C();
    slot = func_80081760(id);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != 0xFF) {
                track = sequence_state->tracks + *index;
                field_800A7FD0[track->driver]->pause(track);
                func_80082404(track, position, &cursor);
                if (!--tracks) break;
            }
            index++;
        }
    }
    func_80083C7C();
    return func_800828F0(id);
}

unsigned func_800828F0(int id)
{
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;
    unsigned position = 0;

    if (!func_8007DD88()) return 0;
    func_80083C3C();
    slot = func_80081760(id);
    if (slot) {
        tracks = slot->trackCount;
        remaining = sequence_state->indexCount;
        index = slot->indices;
        while (remaining--) {
            if (*index != 0xFF) {
                track = sequence_state->tracks + *index;
                if (track->position > position) position = track->position;
                if (!--tracks) break;
            }
            index++;
        }
    }
    func_80083C7C();
    return position;
}
