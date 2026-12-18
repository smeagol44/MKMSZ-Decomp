#include "sequence.h"
#include "audio_message.h"

void func_8007F458(int extra, int value)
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
                    slot->bit3 = 1;
                    slot->bit5 = 0;
                    slot->bit4 = 0;
                    if (!--active) break;
                }
                slot++;
            }
        }
        if (extra) {
            func_800845D0(12);
            func_80084628(&value, 4);
        } else {
            func_800845D0(0);
        }
        func_80083C7C();
    }
}
