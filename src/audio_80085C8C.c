#include "audio_events.h"

extern unsigned char field_800A8184;

void func_80085C8C(void)
{
    static SequenceTrack *track;
    static unsigned char remaining;
    static int count, op;

    remaining = field_800A8190->activeTracks;
    if (remaining) {
        count = field_800A8184;
        track = field_800A8188;
        while (count--) {
            if (track->bit7) {
                if (!track->bit4) {
                    track->field20 += track->step;
                    track->position += track->field20 >> 16;
                    track->field24 += track->field20 >> 16;
                    track->field20 &= 0xFFFF;
                    if (track->bit3 && track->position >= track->limit) {
                        field_800A7FD0[track->driver]->dispatch(track);
                    } else {
                        while (track->field24 >= track->delta && track->bit7 && !track->bit4) {
                            track->field24 -= track->delta;
                            op = *track->command;
                            if (op >= 7 && op < 19) {
                                ((TrackDispatch *)field_800A7FD0[track->driver])->commands[op](track);
                                track->command += field_800A80A0[op];
                                track->command = func_80084860(track->command, &track->delta);
                            } else if (op >= 19 && op < 36) {
                                field_800A813C[op - 19](track);
                                if (track->bit7 && !track->bit1) {
                                    track->command += field_800A80A0[op];
                                    track->command = func_80084860(track->command, &track->delta);
                                } else {
                                    track->bit1 = 0;
                                }
                            } else {
                                field_800A813C[29 - 19](track);
                            }
                        }
                    }
                }
                if (!--remaining) break;
            }
            track++;
        }
    }
    ((TrackDispatch *)field_800A7FD0[field_800A8188->driver])->commands[2](field_800A8188);
}
