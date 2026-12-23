#include "audio_synth.h"


SynthUpdate *__allocParam(void)
{
    Synth *list = alGlobals;
    SynthUpdate *head = list->freeUpdates, *result = 0;
    if (head) {
        result = head;
        list->freeUpdates = result->next;
        result->next = 0;
    }
    return result;
}
