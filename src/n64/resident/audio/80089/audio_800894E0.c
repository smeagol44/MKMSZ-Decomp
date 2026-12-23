#include "audio_synth.h"
extern int osSetIntMask(int);

void synth_register_player(void *storage, AudioPlayer *player)
{
    Synth *synth = storage;
    int mask = osSetIntMask(1);
    player->sample = synth->sample;
    player->next = synth->players;
    synth->players = player;
    osSetIntMask(mask);
}
