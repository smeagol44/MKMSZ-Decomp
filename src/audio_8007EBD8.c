#include "audio_track_setup.h"
#include "audio_bank_stream.h"

void func_8007EBD8(SequenceTrack *track, TrackEntry *entry)
{
    track->field4C = entry->header->length;
    track->field1A = entry->header->fieldE;
    track->field30 = entry->stream;
    track->command = func_80084860(track->field30, &track->delta);
    track->field38 = entry->field4;
}
