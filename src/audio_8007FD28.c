#include "sequence.h"
#include "audio_message.h"

extern unsigned char field_800A81F0;

void wess_apply_music_level(unsigned char value)
{
    unsigned char count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    unsigned char command[2];
    unsigned char *saved;
    SequenceTrack *track;

    if (wess_bank_loaded()) {
        field_800A81F0 = value;
        wess_enter_critical();
        count = field_800A8014;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    tracks = slot->trackCount;
                    remaining = sequence_state->indexCount;
                    index = slot->indices;
                    while (remaining--) {
                        if (*index != WESS_NO_TRACK) {
                            track = sequence_state->tracks + *index;
                            if (track->kind == WESS_MUSIC) {
                                saved = track->command;
                                track->command = command;
                                track->command[0] = WESS_LEVEL;
                                track->command[1] = track->level;
                                track->level = 0;
                                field_800A7FD0[track->driver]->setLevel(track);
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
        wess_leave_critical();
    }
}
