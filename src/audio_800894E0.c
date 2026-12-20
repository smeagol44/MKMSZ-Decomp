#include "audio_synth.h"
extern int func_8008EB50(int);

void synth_register_player(void *storage, AudioPlayer *player)
{
    Synth *synth = storage;
    int mask = func_8008EB50(1);
    player->sample = synth->sample;
    player->next = synth->players;
    synth->players = player;
    func_8008EB50(mask);
}
