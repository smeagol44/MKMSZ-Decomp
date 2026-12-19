#include "audio_markers.h"
#include "audio_message.h"

void func_8007F7D0(unsigned char key, unsigned target)
{
    /* IDO retains these counters and the cursor in private BSS. */
    static unsigned char count, active;
    static AudioMarker *record;

    if (func_8007DD88()) {
        func_80083C3C();
        active = sequence_state->pad8[1];
        count = ((unsigned char *)&field_800A8024)[3];
        /* The comparison is equality-only, even for an inconsistent table. */
        if (active != count) {
            record = sequence_state->field10;
            while (count--) {
                if (!record->active) {
                    /* Do not mark this record active. The stock write skips byte 0. */
                    record->key = key;
                    record->value = 0;
                    record->target = target;
                    sequence_state->pad8[1]++;
                    break;
                }
                record++;
            }
        }
        func_80083C7C();
    }
}
