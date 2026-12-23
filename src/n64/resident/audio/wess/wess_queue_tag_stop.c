#include "sequence.h"
#include "audio_message.h"

void wess_queue_tag_stop(int tag, int useRamp, int releaseMs)
{
    unsigned char count, active;
    SequenceSlot *slot;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        count = wess_slot_count_byte;
        active = sequence_state->activeSlots;
        slot = sequence_state->slots;
        if (active) {
            while (count--) {
                if (slot->active) {
                    if (tag == slot->tag) {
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
            wess_append_opcode(WESS_MSG_RAMP_TAG);
            wess_append_payload(&releaseMs, 4);
        } else {
            wess_append_opcode(WESS_MSG_STOP_TAG);
        }
        wess_append_payload(&tag, 4);
        wess_leave_critical();
    }
}
