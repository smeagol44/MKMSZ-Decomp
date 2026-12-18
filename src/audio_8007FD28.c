#include "sequence.h"
#include "audio_message.h"

extern unsigned char field_800A81F0;

void func_8007FD28(unsigned char value)
{
    unsigned char count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    unsigned char command[2];
    unsigned char *saved;
    SequenceTrack *track;

    if (func_8007DD88()) {
        field_800A81F0 = value;
        func_80083C3C();
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    tracks = slot->trackCount;
                    remaining = sequence_state->indexCount;
                    index = slot->indices;
                    while (remaining--) {
                        if (*index != 0xFF) {
                            track = sequence_state->tracks + *index;
                            if (track->kind == 1) {
                                saved = track->command;
                                track->command = command;
                                track->command[0] = 12;
                                track->command[1] = track->level;
                                track->level = 0;
                                field_800A7FD0[track->driver]->update(track);
                                track->command = saved;
                            }
                            if (!--tracks) break;
                        }
                        index++;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_80083C7C();
    }
}
