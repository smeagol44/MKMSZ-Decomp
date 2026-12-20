#include "track_params.h"
#include "audio_message.h"

void wess_set_handle_tempo(int handle, short tempo)
{
    int step;
    SequenceSlot *slot;
    int remaining, tracks;
    unsigned char *index;
    SequenceTrack *track;

    if (wess_bank_loaded()) {
        step = 0;
        wess_enter_critical();
        slot = wess_find_reserved_slot(handle);
        if (slot) {
            tracks = slot->trackCount;
            remaining = sequence_state->indexCount;
            index = slot->indices;
            /* A zero result forces a fresh conversion at the next live index. */
            while (remaining--) {
                if (*index != WESS_NO_TRACK) {
                    track = sequence_state->tracks + *index;
                    track->tempo = tempo;
                    if (!step)
                        step = wess_compute_track_step(wess_tick_rate(), track->pulsesPerBeat, track->tempo);
                    track->step = step;
                    if (!--tracks) break;
                }
                index++;
            }
        }
        wess_leave_critical();
    }
}
