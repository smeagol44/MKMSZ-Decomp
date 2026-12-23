#ifndef AURORA_PLAY_H
#define AURORA_PLAY_H
#include "render.h"
typedef struct Play Play;
Play *play_open(const char *path, bool replay, bool muted, unsigned retry, unsigned difficulty);
Play *campaign_open(const char *path, bool replay, bool muted, unsigned number, unsigned retry,
                    unsigned difficulty, bool resume);
bool campaign_verify(const char *path);
void play_close(Play *game);
bool play_advance(Play *game, Simulation *clock, uint64_t now, bool blend, Frame *frame);
bool play_verify(const char *path);
uint16_t play_buttons(unsigned held);
#endif
