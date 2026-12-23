#include "audio_synth.h"


void __freeParam(SynthUpdate *entry)
{
    Synth *list = alGlobals;
    entry->next = list->freeUpdates;
    list->freeUpdates = entry;
}
