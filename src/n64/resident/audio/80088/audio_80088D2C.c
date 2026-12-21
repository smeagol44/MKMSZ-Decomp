#include "audio_synth.h"
extern void synth_clear_players(int *);

void synth_detach(int *word)
{
    if (field_800A8210) {
        synth_clear_players(word);
        field_800A8210 = 0;
    }
}
