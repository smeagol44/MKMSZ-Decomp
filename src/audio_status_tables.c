#include "audio_bank.h"

/* Four returned 128-byte buffers immediately precede audio_payload.
 * Without a state, return the previous contents unchanged. */
extern unsigned char field_800BA5A0[128], field_800BA620[128];
extern unsigned char field_800BA6A0[128], field_800BA720[128];

unsigned char *func_80083EE0(void)
{
    SequenceState *state = func_8007DD54();
    int n, i;

    n = (unsigned)field_800A8014 >= 128 ? 127 : field_800A8014;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->slots[i].active) field_800BA5A0[i] = '1';
            else field_800BA5A0[i] = '0';
        }
        field_800BA5A0[n] = 0;
    }
    return field_800BA5A0;
}

unsigned char *func_80084080(void)
{
    SequenceState *state = func_8007DD54();
    int n, i;

    n = (unsigned)field_800A8018 >= 128 ? 127 : field_800A8018;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->tracks[i].bit7) field_800BA620[i] = '1';
            else field_800BA620[i] = '0';
        }
        field_800BA620[n] = 0;
    }
    return field_800BA620;
}

int func_8008421C(int index)
{
    SequenceState *state = func_8007DD54();
    if (state) return state->tracks[index].level;
    return -1;
}

unsigned char *func_80084268(void)
{
    SequenceState *state = func_8007DD54();
    int n, i;

    n = (unsigned)field_800A800C >= 128 ? 127 : field_800A800C;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->voices[i].active) field_800BA6A0[i] = '1';
            else field_800BA6A0[i] = '0';
        }
        field_800BA6A0[n] = 0;
    }
    return field_800BA6A0;
}

unsigned char *func_80084404(void)
{
    SequenceState *state = func_8007DD54();
    int n, i;

    n = (unsigned)field_800A800C >= 128 ? 127 : field_800A800C;
    if (state) {
        for (i = 0; i < n; i++) {
            if (state->voices[i].releasing) field_800BA720[i] = '1';
            else field_800BA720[i] = '0';
        }
        field_800BA720[n] = 0;
    }
    return field_800BA720;
}
