#include "audio_synth.h"
extern void func_800894D0(int *);

void func_80088D2C(int *word)
{
    if (field_800A8210) {
        func_800894D0(word);
        field_800A8210 = 0;
    }
}
