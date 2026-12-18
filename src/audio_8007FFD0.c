#include "sequence.h"
#include "audio_message.h"

void func_8007FFD0(int id, int mode)
{
    int count, active;
    SequenceSlot *slot;

    if (func_8007DDAC(id)) {
        func_80083C3C();
        count = field_800A8014;
        active = sequence_state->active;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (id == slot->sequence) slot->bit5 = 1;
                    if (!--active) break;
                }
                slot++;
            }
        }
        func_800845D0(6);
        func_80084628(&id, 4);
        func_80084628(&mode, 4);
        func_80083C7C();
    }
}
