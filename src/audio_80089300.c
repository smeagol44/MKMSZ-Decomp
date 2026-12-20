#include "audio_synth.h"

void synth_collect_pending(Synth *synth)
{
    PairLink *node;
    while ((node = synth->pending.next) != 0) {
        audio_unlink_node(node);
        audio_insert_after(node, &synth->available);
    }
}
