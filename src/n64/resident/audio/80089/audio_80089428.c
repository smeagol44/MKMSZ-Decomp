#include "audio_synth.h"
#include "library_diagnostic.h"

extern char field_800B3D90[], field_800B3D94[];

unsigned __nextSampleTime(Synth *synth, AudioPlayer **current)
{
    AudioPlayer *player;
    int minimum = 0x7FFFFFFF;

    if (!synth->players)
        libultra_assert(field_800B3D90, field_800B3D94, 0x133);
    *current = 0;
    for (player = synth->players; player; player = player->next) {
        if ((int)(player->sample - synth->sample) < minimum) {
            *current = player;
            minimum = player->sample - synth->sample;
        }
    }
    return (*current)->sample;
}
