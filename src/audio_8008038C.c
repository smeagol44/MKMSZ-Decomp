#include "sequence.h"
#include "audio_message.h"

void func_8008038C(int id)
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
                    if (id == slot->sequence && slot->bit4) {
                        slot->bit4 = 0;
                        tracks = slot->trackCount;
                        remaining = sequence_state->indexCount;
                        index = slot->indices;
                        while (remaining--) {
                            if (*index != 0xFF) {
                                track = sequence_state->tracks + *index;
                                func_8007FF30(track, slot);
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
