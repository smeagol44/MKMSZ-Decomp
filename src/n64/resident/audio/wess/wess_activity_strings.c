#include "audio_bank.h"

/* Four returned 128-byte buffers immediately precede audio_payload.
 * Without a state, return the previous contents unchanged. */
extern unsigned char field_800BA5A0[128], field_800BA620[128];
extern unsigned char field_800BA6A0[128], field_800BA720[128];

unsigned char *wess_slot_activity_string(void)
{
    SequenceState *state = wess_state();
    int n, i;

    n = (unsigned)wess_slot_count >= 128 ? 127 : wess_slot_count;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->slots[i].active) field_800BA5A0[i] = '1';
            else field_800BA5A0[i] = '0';
        }
        field_800BA5A0[n] = 0;
    }
    return field_800BA5A0;
}

unsigned char *wess_track_activity_string(void)
{
    SequenceState *state = wess_state();
    int n, i;

    n = (unsigned)field_800A8018 >= 128 ? 127 : field_800A8018;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->tracks[i].active) field_800BA620[i] = '1';
            else field_800BA620[i] = '0';
        }
        field_800BA620[n] = 0;
    }
    return field_800BA620;
}

int wess_track_level(int index)
{
    SequenceState *state = wess_state();
    if (state) return state->tracks[index].level;
    return -1;
}

unsigned char *wess_voice_activity_string(void)
{
    SequenceState *state = wess_state();
    int n, i;

    n = (unsigned)wess_voice_limit >= 128 ? 127 : wess_voice_limit;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->voices[i].active) field_800BA6A0[i] = '1';
            else field_800BA6A0[i] = '0';
        }
        field_800BA6A0[n] = 0;
    }
    return field_800BA6A0;
}

unsigned char *wess_voice_release_string(void)
{
    SequenceState *state = wess_state();
    int n, i;

    n = (unsigned)wess_voice_limit >= 128 ? 127 : wess_voice_limit;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->voices[i].releasing) field_800BA720[i] = '1';
            else field_800BA720[i] = '0';
        }
        field_800BA720[n] = 0;
    }
    return field_800BA720;
}
