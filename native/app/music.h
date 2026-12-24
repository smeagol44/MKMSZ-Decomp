#ifndef AURORA_MUSIC_H
#define AURORA_MUSIC_H
#include "sound.h"

typedef struct Music Music;
Music *music_open(const uint8_t *rom, bool offline);
void music_close(Music *music);
void music_pause(Music *music, bool pause);
void music_volume(Music *music, unsigned percent);
bool music_start(Music *music, Stage *stage);
bool music_check(Music *music, unsigned step, unsigned length);
#endif
