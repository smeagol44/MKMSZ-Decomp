#include "audio_markers.h"
#include "audio_message.h"

void wess_remove_marker(unsigned char key)
{
    /* IDO retains these counters and the cursor in private BSS. */
    static unsigned char count, active;
    static AudioMarker *record;

    if (wess_bank_loaded()) {
        wess_enter_critical();
        active = sequence_state->markerCount;
        if (active) {
            count = ((unsigned char *)&wess_marker_count)[3];
            record = sequence_state->markers;
            while (count--) {
                if (record->active) {
                    if (key == *(unsigned char *)&record->key) {
                        record->active = 0;
                        sequence_state->markerCount--;
                        break;
                    }
                    if (!--active) break;
                }
                record++;
            }
        }
        wess_leave_critical();
    }
}
