#include "sequence.h"
#include "audio_message.h"

void wess_queue_event_pause(int id, int mode)
{
    int count, active;
    SequenceSlot *slot;

    if (wess_has_event(id)) {
        wess_enter_critical();
        count = wess_slot_count;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (id == slot->sequence) slot->pausePending = 1;
                    if (!--active) break;
                }
                slot++;
            }
        }
        wess_append_opcode(WESS_MSG_PAUSE_SEQUENCE);
        wess_append_payload(&id, 4);
        wess_append_payload(&mode, 4);
        wess_leave_critical();
    }
}
