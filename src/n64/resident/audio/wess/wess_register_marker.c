#include "audio_markers.h"
#include "audio_message.h"

void wess_register_marker(unsigned char key, unsigned target)
{
    /* IDO retains these counters and the cursor in private BSS. */
    static unsigned char count, active;
    static AudioMarker *record;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        active = sequence_state->markerCount;
        count = ((unsigned char *)&wess_marker_count)[3];
        /* The comparison is equality-only, even for an inconsistent table. */
        if (active != count) {
            record = sequence_state->markers;
            while (count--) {
                if (!record->active) {
                    /* Do not mark this record active. The stock write skips byte 0. */
                    record->key = key;
                    record->value = 0;
                    record->target = target;
                    sequence_state->markerCount++;
                    break;
                }
                record++;
            }
        }
        wess_leave_critical();
    }
}
