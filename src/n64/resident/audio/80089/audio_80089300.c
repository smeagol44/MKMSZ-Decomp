#include "audio_synth.h"

void _collectPVoices(Synth *synth)
{
    PairLink *node;
    while ((node = synth->pending.next) != 0) {
        alUnlink(node);
        alLink(node, &synth->available);
    }
}
