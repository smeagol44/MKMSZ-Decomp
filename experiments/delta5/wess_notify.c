/* Trial only, preserved from PR #122. Producer and callback signature
   unproven. Not a production implementation. See README.md. */
#include "../../src/n64/include/audio_events.h"

typedef struct {
    unsigned char active, key;
    short value;
    void (*notify)(int, int);
} EventRecord;

extern int field_800A8024;

void func_80084C44(SequenceTrack *track)
{
    static unsigned char prefix[2], count, left;
    static EventRecord *record;

    /* Delta V: field names migrated to the current SequenceState view. */
    left = field_800A8190->markerCount;
    if (left) {
        count = ((unsigned char *)&field_800A8024)[3];
        record = (EventRecord *)field_800A8190->markers;
        while (count--) {
            if (record->active) {
                if (track->command[1] == ((unsigned char *)record)[1]) {
                    record->value = EVENT_SHORT(track->command, 2);
                    record->notify(record->key, record->value);
                    break;
                }
                if (!--left) break;
            }
            record++;
        }
    }
}
