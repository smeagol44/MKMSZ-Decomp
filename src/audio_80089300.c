#include "audio_synth.h"

void func_80089300(Synth *synth)
{
    PairLink *node;
    while ((node = synth->pending.next) != 0) {
        func_80088D7C(node);
        func_80088D5C(node, &synth->available);
    }
}
