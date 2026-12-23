#include "sequence.h"
#include "audio_message.h"

void wess_queue_global_resume(int restartVoices)
{
    int count, active;
    SequenceSlot *slot;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        count = wess_slot_count;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    slot->resumePending = 1;
                    if (!--active) break;
                }
                slot++;
            }
        }
        wess_append_opcode(WESS_MSG_RESUME_ALL);
        wess_append_payload(&restartVoices, 4);
        wess_leave_critical();
    }
}
