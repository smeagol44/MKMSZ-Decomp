#include "sequence.h"
#include "audio_message.h"

void wess_queue_event_stop(int id, int useRamp, int releaseMs)
{
    unsigned char count, active;
    SequenceSlot *slot;

    if (wess_has_event(id)) {
        wess_enter_critical();
        count = wess_slot_count_byte;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (id == slot->sequence) {
                        slot->stopPending = 1;
                        slot->pausePending = 0;
                        slot->resumePending = 0;
                    }
                    if (!--active) break;
                }
                slot++;
            }
        }
        if (useRamp) {
            wess_append_opcode(WESS_MSG_RAMP_SEQUENCE);
            wess_append_payload(&releaseMs, 4);
        } else {
            wess_append_opcode(WESS_MSG_STOP_SEQUENCE);
        }
        wess_append_payload(&id, 4);
        wess_leave_critical();
    }
}
