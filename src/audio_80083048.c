#include "track_params.h"
#include "audio_message.h"
extern unsigned char field_800BA560[];

void func_80083048(int id, int index, unsigned char first, unsigned char second)
{
    SequenceTrack *track;
    unsigned char *saved;

    if (func_8007DD88()) {
        func_80083C3C();
        track = func_800817C0(id, index);
        if (track) {
            saved = track->command;
            track->command = field_800BA560;
            track->command[0] = 17;
            track->command[1] = first;
            track->command[2] = second;
            field_800A7FD0[track->driver]->command17(track);
            track->command = saved;
        }
        func_80083C7C();
    }
}
