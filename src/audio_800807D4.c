#include "sequence.h"
#include "audio_message.h"

void func_800807D4(int mode)
{
    int count, active;
    SequenceSlot *slot;

    if (func_8007DD88()) {
        func_80083C3C();
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    slot->bit4 = 1;
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_800845D0(9);
        func_80084628(&mode, 4);
        func_80083C7C();
    }
}
