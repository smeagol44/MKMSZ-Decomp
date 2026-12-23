#include "audio_events.h"
extern int field_800A8018;
extern unsigned char field_800A8184;

void wess_initialize_event_driver(SequenceState *state)
{
    wess_driver_state = state;
    wess_tracks = wess_driver_state->tracks;
    wess_slots = wess_driver_state->slots;
    field_800A8184 = field_800A8018;
}
