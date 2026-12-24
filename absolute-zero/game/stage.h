#ifndef AZ_STAGE_H
#define AZ_STAGE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { STAGE_HZ = 30 }; /* steps per second of the original frame loop */
enum { TAPE_LENGTH = 4461, CAMPAIGN_LENGTH = 37376, STAGE_EXIT = 4381, MAX_ENEMIES = 4 };
typedef struct Stage Stage;
struct Machine;
typedef struct {
    int slot, kind, x, y, health, action;
} FighterState;
typedef struct {
    unsigned step, retraces;
    int selector, lock, gates, finish, lives, stage;
    int xp, tier, mana;
    uint32_t awards;
    int slots[10];
    unsigned overlay;
    bool inventory, ended;
    int item_slot, power_index, power_page;
    char items[10][24], description[12][40];
    unsigned projected, entries;
    FighterState player, enemies[MAX_ENEMIES];
    int enemy_count, columns[4];
} StageState;

/* The caller retains the read-only image for the lifetime of the stage. */
Stage *stage_open(const uint8_t *rom, size_t size, unsigned retry);
Stage *stage_start(const uint8_t *rom, size_t size, unsigned retry, unsigned difficulty);
/* Live campaigns run stock sound requests even without an audio device.
 * Reference mode preserves the random sequence used to record Sigma VI. */
typedef enum { TEMPLE_REGRESSION, CAMPAIGN_LIVE, CAMPAIGN_REFERENCE } StageMode;
Stage *campaign_start(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                      StageMode mode);
/* Local 0x800-byte game save, not a whole Controller Pak. The caller
 * owns this storage until the campaign is closed. Only live play writes. */
/* The story's end and the credits, in the place of a stage. */
enum { ENDING = 11 };
enum { SAVE_SIZE = 0x800 };
typedef struct {
    uint8_t bytes[SAVE_SIZE];
    bool present, blocked;
    void *context;
    bool (*commit)(void *context, const uint8_t *data);
} CampaignSave;
Stage *campaign_play(const uint8_t *rom, size_t size, unsigned number, unsigned retry, unsigned difficulty,
                     CampaignSave *save, bool resume);
uint16_t campaign_pad(unsigned step);
void stage_close(Stage *s);
const char *stage_error(const Stage *s);
const StageState *stage_state(const Stage *s);
bool stage_step(Stage *s, uint16_t actions);
uint16_t stage_pad(unsigned step);
/* Whether a Rumble Pak would run its motor now. Only live play knows. */
bool stage_shakes(const Stage *s);
/* True while the pages of the story or the credits show. */
bool stage_reading(Stage *stage);

/* The guest machine inside, for byward/lift.h's statistics and for checks. */
struct Machine *stage_machine(Stage *s);
#endif
