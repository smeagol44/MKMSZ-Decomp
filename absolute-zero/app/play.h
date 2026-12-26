#ifndef AZ_PLAY_H
#define AZ_PLAY_H
#include "picture.h"
#include "clip.h"
#include "roster.h"
#include <byward/mixer.h>
typedef struct Play Play;
Play *play_training(const char *path, const Roster *roster, bool muted);
void play_portrait(const char *path, unsigned kind, RosterMember *m);
bool play_versus(Play *p, Ruleset rules, TrainingEdit edit);
bool play_configure(Play *p, TrainingEdit edit);
unsigned play_rate(const Play *p);
const Fighters *play_fighters(const Play *p);
Play *play_open(const char *path, bool replay, bool muted, unsigned retry, unsigned difficulty);
/* folder holds campaign.sav and ends in a separator. Reference runs never
 * use it. */
Play *campaign_open(const char *path, const char *folder, bool replay, bool muted, unsigned number, unsigned retry,
                    unsigned difficulty, bool resume);
/* A game whose stages come from elsewhere, such as the Randomizer's. Folder
 * as above, or NULL for a game that keeps no save of its own. The source has
 * to outlive the game, and closes nothing. */
typedef struct {
    void *context;
    Stage *(*open)(void *context, CampaignSave *save);
    bool (*stepped)(void *context, const Stage *stage); /* false: the game is over */
    const struct RunPicture *(*picture)(void *context, const Stage *stage, bool blend);
    const uint8_t *image; /* for the sound, or NULL */
    size_t size;
    PlayStart start;
    const ClipRules *rules; /* copied by play_from */
    const Progress *current; /* for an explicit restart */
    Randomizer *engine;
} PlaySource;
Play *play_from(const char *path, const char *folder, const PlaySource *source, bool muted);
bool campaign_verify(const char *path);
void play_close(Play *game);
bool play_requested_clip(Play *game);
const Clip *play_clip(const Play *game);
/* Sound only. The caller stops passing time to play_advance. */
void play_pause(Play *game, bool pause);
void play_levels(Play *game, MixerLevels levels);
/* The game asked for its title screen. */
bool play_ended(const Play *game);
bool play_shakes(const Play *game);
/* Follow the frame's look and shape, also while no time passes. */
bool play_look(Play *game, Frame *frame);
bool play_advance(Play *game, Session *session, uint64_t now, bool blend, Frame *frame);
/* Isolated playback. The clip outlives the player. tick is one-based,
 * including the hidden prefix. Call in small batches while preparing. */
Play *watch_open(const char *rom, const char *donor, const Roster *roster, const Clip *clip, bool muted);
bool watch_reach(Play *p, unsigned tick, double alpha, Frame *frame);
bool play_verify(const char *path);
uint16_t play_buttons(unsigned held);
#endif
