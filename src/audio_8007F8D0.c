#include "audio_markers.h"
#include "audio_message.h"

void func_8007F8D0(unsigned char key)
{
    /* IDO retains these counters and the cursor in private BSS. */
    static unsigned char count, active;
    static AudioMarker *record;

    if (func_8007DD88()) {
        func_80083C3C();
        active = sequence_state->pad8[1];
        if (active) {
            count = ((unsigned char *)&field_800A8024)[3];
            record = sequence_state->field10;
            while (count--) {
                if (record->active) {
                    if (key == *(unsigned char *)&record->key) {
                        record->active = 0;
                        sequence_state->pad8[1]--;
                        break;
                    }
                    if (!--active) break;
                }
                record++;
            }
        }
        func_80083C7C();
    }
}
