#include "sequence.h"
#include "audio_message.h"

int wess_tag_status(int tag)
{
    /* The stock 0x30 frame leaves its final eight bytes unused. */
    unsigned char unused[8];
    int result;
    unsigned char count, active;
    SequenceSlot *slot;

    if (!wess_bank_loaded()) return 1;
    result = 1;
    wess_enter_critical();
    count = wess_slot_count_byte;
    active = sequence_state->activeSlots;
    slot = sequence_state->slots;
    if (active) {
        while (count--) {
            if (slot->active) {
                if (tag == slot->tag) {
                    if (slot->status == 0) result = 2;
                    else if (slot->status == 1) result = 3;
                }
                if (!--active) break;
            }
            slot++;
        }
    }
    wess_leave_critical();
    return result;
}
