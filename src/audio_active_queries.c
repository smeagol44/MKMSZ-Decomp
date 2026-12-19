#include "sequence.h"
#include "audio_message.h"

/* The stock frames reserve 12 or 16 unused bytes above the result spill.
 * Callers of the list routines must supply space for every distinct key. */
int func_80081410(int id)
{
    unsigned char unused[12];
    int found;
    int remaining, active;
    SequenceSlot *slot;

    if (!func_8007DDAC(id)) return 0;
    found = 0;
    func_80083C3C();
    remaining = field_800A8014;
    active = sequence_state->active;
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
    func_80083C7C();
    return found;
}

int func_800814C8(int *out)
{
    unsigned char unused[16];
    int count, remaining, active;
    int seen, i;
    SequenceSlot *slot;

    if (!func_8007DD88()) return 0;
    count = 0;
    func_80083C3C();
    remaining = field_800A8014;
    active = sequence_state->active;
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
    func_80083C7C();
    return count;
}

int func_800815B4(int handle)
{
    unsigned char unused[12];
    int found;
    int remaining, active;
    SequenceSlot *slot;

    if (!func_8007DD88()) return 0;
    found = 0;
    func_80083C3C();
    remaining = field_800A8014;
    active = sequence_state->active;
    slot = sequence_state->slots;
    if (active) {
        while (remaining--) {
            if (slot->active) {
                if (handle == slot->handle) found++;
                if (!--active) break;
            }
            slot++;
        }
    }
    func_80083C7C();
    return found;
}

int func_8008166C(int *out)
{
    unsigned char unused[16];
    int count, remaining, active;
    int seen, i;
    SequenceSlot *slot;

    if (!func_8007DD88()) return 0;
    count = 0;
    func_80083C3C();
    remaining = field_800A8014;
    active = sequence_state->active;
    slot = sequence_state->slots;
    if (active) {
        while (remaining--) {
            if (slot->active) {
                seen = 0;
                for (i = 0; i < count; i++) {
                    if (slot->handle == out[i]) {
                        seen = 1;
                        break;
                    }
                }
                if (!seen) out[count++] = slot->handle;
                if (!--active) break;
            }
            slot++;
        }
    }
    func_80083C7C();
    return count;
}
