#include "sequence.h"
#include "audio_message.h"

void func_80081038(int id, int extra, int value)
{
    unsigned char count, active;
    SequenceSlot *slot;

    if (func_8007DD88()) {
        func_80083C3C();
        count = field_800A8017;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (id == slot->handle) {
                        slot->bit3 = 1;
                        slot->bit5 = 0;
                        slot->bit4 = 0;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        if (extra) {
            func_800845D0(14);
            func_80084628(&value, 4);
        } else {
            func_800845D0(10);
        }
        func_80084628(&id, 4);
        func_80083C7C();
    }
}
