#include "sequence.h"
#include "audio_message.h"

void func_800800D8(int id, int mode)
{
    int count, active;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (func_8007DDAC(id)) {
        func_80083C3C();
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (id == slot->sequence && slot->bit5) {
                        slot->bit5 = 0;
                        tracks = slot->trackCount;
                        remaining = sequence_state->indexCount;
                        index = slot->indices;
                        while (remaining--) {
                            if (*index != 0xFF) {
                                track = sequence_state->tracks + *index;
                                func_8007FF80(track, slot);
                                if (mode == 1) field_800A7FD0[track->driver]->pause(track);
                                if (!--tracks) break;
                            }
                            index++;
                        }
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_80083C7C();
    }
}
