#include "audio_events.h"

extern unsigned char field_800A8184;

void wess_advance_tracks(void)
{
    static SequenceTrack *track;
    static unsigned char remaining;
    static int count, op;

    remaining = field_800A8190->activeTracks;
    if (remaining) {
        count = field_800A8184;
        track = field_800A8188;
        while (count--) {
            if (track->active) {
                if (!track->stopped) {
                    /* Carry whole pulses into both counters and retain the fraction. */
                    track->fraction += track->step;
                    track->position += track->fraction >> 16;
                    track->elapsed += track->fraction >> 16;
                    track->fraction &= 0xFFFF;
                    if (track->hasLimit && track->position >= track->limit) {
                        field_800A7FD0[track->driver]->stopTrack(track);
                    } else {
                        while (track->elapsed >= track->delta && track->active && !track->stopped) {
                            track->elapsed -= track->delta;
                            op = *track->command;
                            if (op >= WESS_PATCH && op < WESS_MARKER) {
                                ((TrackDispatch *)field_800A7FD0[track->driver])->commands[op](track);
                                track->command += field_800A80A0[op];
                                track->command = wess_decode_delta(track->command, &track->delta);
                            } else if (op >= WESS_MARKER && op < WESS_COMMAND_COUNT) {
                                field_800A813C[op - WESS_MARKER](track);
                                if (track->active && !track->skipAdvance) {
                                    track->command += field_800A80A0[op];
                                    track->command = wess_decode_delta(track->command, &track->delta);
                                } else {
                                    track->skipAdvance = 0;
                                }
                            } else {
                                field_800A813C[WESS_END_SEQUENCE - WESS_MARKER](track);
                            }
                        }
                    }
                }
                if (!--remaining) break;
            }
            track++;
        }
    }
    /* The first track selects the poll driver, including on idle ticks. */
    ((TrackDispatch *)field_800A7FD0[field_800A8188->driver])->commands[WESS_POLL](field_800A8188);
}
