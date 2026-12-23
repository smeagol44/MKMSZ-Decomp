#include "audio_events.h"

void wess_track_tempo(SequenceTrack *track)
{
    track->tempo = EVENT_SHORT(track->command, 1);
    track->step = wess_compute_track_step(wess_tick_rate(), track->pulsesPerBeat, track->tempo);
}
