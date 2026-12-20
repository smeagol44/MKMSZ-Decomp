#include "audio_synth.h"

extern char field_800B3D90[], field_800B3D94[];
extern void func_8008FB70(char *, char *, int);

unsigned synth_next_player(Synth *synth, AudioPlayer **current)
{
    AudioPlayer *player;
    int minimum = 0x7FFFFFFF;

    if (!synth->players)
        func_8008FB70(field_800B3D90, field_800B3D94, 0x133);
    *current = 0;
    for (player = synth->players; player; player = player->next) {
        if ((int)(player->sample - synth->sample) < minimum) {
            *current = player;
            minimum = player->sample - synth->sample;
        }
    }
    return (*current)->sample;
}
