#ifndef AZ_PLAY_H
#define AZ_PLAY_H
#include "picture.h"
#include <byward/mixer.h>
typedef struct Play Play;
Play *play_open(const char *path, bool replay, bool muted, unsigned retry, unsigned difficulty);
/* folder holds campaign.sav and ends in a separator. Reference runs never
 * use it. */
Play *campaign_open(const char *path, const char *folder, bool replay, bool muted, unsigned number, unsigned retry,
                    unsigned difficulty, bool resume);
bool campaign_verify(const char *path);
void play_close(Play *game);
/* Sound only. The caller stops passing time to play_advance. */
void play_pause(Play *game, bool pause);
void play_levels(Play *game, MixerLevels levels);
/* The game asked for its title screen. */
bool play_ended(const Play *game);
bool play_shakes(const Play *game);
/* Follow the frame's look and shape, also while no time passes. */
bool play_look(Play *game, Frame *frame);
bool play_advance(Play *game, Session *session, uint64_t now, bool blend, Frame *frame);
bool play_verify(const char *path);
uint16_t play_buttons(unsigned held);
#endif
