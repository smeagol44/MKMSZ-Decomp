#include "audio_synth.h"
extern void alSynDelete(int *);

void alClose(int *word)
{
    if (alGlobals) {
        alSynDelete(word);
        alGlobals = 0;
    }
}
