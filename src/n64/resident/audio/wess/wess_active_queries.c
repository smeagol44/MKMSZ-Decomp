#include "sequence.h"
#include "audio_message.h"

/* The stock frames reserve 12 or 16 unused bytes above the result spill.
 * Callers of the list routines must supply space for every distinct key. */
int wess_count_event_instances(int id)
{
    unsigned char unused[12];
    int found;
    int remaining, active;
    SequenceSlot *slot;

    if (!wess_has_event(id)) return 0;
    found = 0;
    wess_enter_critical();
    remaining = wess_slot_count;
    active = sequence_state->activeSlots;
    slot = sequence_state->slots;
    if (active) {
        while (remaining--) {
            if (slot->active) {
                if (id == slot->sequence) found++;
                if (!--active) break;
            }
            slot++;
        }
    }
    wess_leave_critical();
    return found;
}

int wess_list_active_events(int *out)
{
    unsigned char unused[16];
    int count, remaining, active;
    int seen, i;
    SequenceSlot *slot;

    if (!wess_bank_loaded()) return 0;
    count = 0;
    wess_enter_critical();
    remaining = wess_slot_count;
    active = sequence_state->activeSlots;
    slot = sequence_state->slots;
    if (active) {
        while (remaining--) {
            if (slot->active) {
                seen = 0;
                for (i = 0; i < count; i++) {
                    if (slot->sequence == out[i]) {
                        seen = 1;
                        break;
                    }
                }
                if (!seen) out[count++] = slot->sequence;
                if (!--active) break;
            }
            slot++;
        }
    }
    wess_leave_critical();
    return count;
}

int wess_count_tag_instances(int tag)
{
    unsigned char unused[12];
    int found;
    int remaining, active;
    SequenceSlot *slot;

    if (!wess_bank_loaded()) return 0;
    found = 0;
    wess_enter_critical();
    remaining = wess_slot_count;
    active = sequence_state->activeSlots;
    slot = sequence_state->slots;
    if (active) {
        while (remaining--) {
            if (slot->active) {
                if (tag == slot->tag) found++;
                if (!--active) break;
            }
            slot++;
        }
    }
    wess_leave_critical();
    return found;
}

int wess_list_active_tags(int *out)
{
    unsigned char unused[16];
    int count, remaining, active;
    int seen, i;
    SequenceSlot *slot;

    if (!wess_bank_loaded()) return 0;
    count = 0;
    wess_enter_critical();
    remaining = wess_slot_count;
    active = sequence_state->activeSlots;
    slot = sequence_state->slots;
    if (active) {
        while (remaining--) {
            if (slot->active) {
                seen = 0;
                for (i = 0; i < count; i++) {
                    if (slot->tag == out[i]) {
                        seen = 1;
                        break;
                    }
                }
                if (!seen) out[count++] = slot->tag;
                if (!--active) break;
            }
            slot++;
        }
    }
    wess_leave_critical();
    return count;
}
