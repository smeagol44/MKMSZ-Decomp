#include "sequence.h"
#include "audio_message.h"

int func_8007EFA0(int id)
{
    /* The stock 0x30 frame leaves its final eight bytes unused. */
    unsigned char unused[8];
    int result;
    unsigned char count, active;
    SequenceSlot *slot;

    if (!func_8007DDAC(id)) return 0;
    result = 1;
    func_80083C3C();
    count = field_800A8017;
    active = sequence_state->active;
    slot = sequence_state->slots;
    if (active) {
        while (count--) {
            if (slot->active) {
                if (id == slot->sequence) {
                    if (slot->status == 0) result = 2;
                    else if (slot->status == 1) result = 3;
                }
                if (!--active) break;
            }
            slot++;
        }
    }
    func_80083C7C();
    return result;
}
