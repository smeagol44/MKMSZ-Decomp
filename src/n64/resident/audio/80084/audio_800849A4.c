#include "audio_events.h"
extern int field_800A8018;
extern unsigned char field_800A8184;

void wess_initialize_event_driver(SequenceState *state)
{
    field_800A8190 = state;
    field_800A8188 = field_800A8190->tracks;
    field_800A818C = field_800A8190->slots;
    field_800A8184 = field_800A8018;
}
