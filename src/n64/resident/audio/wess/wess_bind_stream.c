#include "audio_track_setup.h"
#include "audio_bank_stream.h"

void wess_bind_stream(SequenceTrack *track, TrackEntry *entry)
{
    track->loadedLength = entry->header->length;
    track->loadedLabelCount = entry->header->labelCount;
    track->stream = entry->stream;
    track->command = wess_decode_delta(track->stream, &track->delta);
    track->labels = entry->labels;
}
