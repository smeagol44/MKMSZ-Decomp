#ifndef AZ_RUN_H
#define AZ_RUN_H
/* A run in play: what the player has found, what the stages remember of it,
 * and the places where the game asks. All of it is host code beside the
 * unchanged game (extension.h). A run outlives the stage: the application
 * keeps the Progress, starts any stage from it and stores it. */
#include "image.h"
#include "fighters.h"
#include "moves.h"
#include "outfit.h"
#include "stage.h"
#include "toasty.h"

enum { BOXES = 4, SLOTS = 10, KEY_PAGE = 0, SPARKS = 3, NEWS = 8, NO_ITEM = -1 };
typedef struct {
    PlanOptions plan;
    int difficulty;      /* 0 to 4 */
    int lives, continues; /* 1 to 10, 0 to 5 */
    bool keep_health;    /* from stage to stage */
    bool story;          /* the scenes between stages */
    bool all_keys, all_powers; /* for trying things out */
} RunOptions;

/* What a run in a multiworld remembers beside its places, because there items
 * also come from elsewhere. All zero in every other run. */
typedef struct {
    uint32_t keys;            /* KEY() of those that it has */
    uint32_t received;        /* so many of the server's items are dealt with */
    uint8_t stages;           /* those that are open, a bit for each of world_stages */
    uint16_t have;            /* single powers, a bit each in the stock order */
    uint8_t order[POWERS];    /* and all nine, those that it has first */
    uint8_t given[(PLACES_WITH_CLEARS + 7) / 8]; /* an own item was taken out here, so the server's copy is no second one */
    uint16_t owed[FIRST_KEY]; /* consumables that wait for room, by reward */
    uint8_t traps[TRAPS];     /* that wait for play */
    bool doomed;              /* another player has fallen, and he is about to */
    uint32_t mourned;         /* so many of the falls were for others */
    bool won;                 /* Shinnok was beaten at some time */
} Share;
typedef struct {
    uint8_t collected[(PLACES_WITH_CLEARS + 7) / 8];
    uint8_t cleared;               /* a bit for each of world_stages */
    uint8_t powers, sparks;
    /* Consumables. The page that the game shows is one of these or the keys
     * that belong to the stage, KEY_PAGE. */
    int8_t box[BOXES][SLOTS];
    uint8_t page;
    uint8_t owed_count, owed[PLACES_WITH_CLEARS]; /* found, but no room */
    int8_t stage;                  /* the last one, or -1 */
    int32_t xp;
    int16_t lives, continues, health; /* lives to spare; health 0: full */
    bool over, won;
    uint32_t steps, falls;         /* time in stages; lives lost */
    Share share;
} Progress;

/* What the display tells about: the latest rewards. page: where the item
 * went, or NEWS_NO_ROOM; for a power, how many there are now. */
enum { NEWS_NO_ROOM = 255 };
typedef struct {
    uint32_t step;
    uint8_t place, reward, page;
} News;
typedef struct {
    Progress run;
    uint32_t news_count;
    News news[NEWS]; /* a ring */
    /* Between the services of one stage. Guest addresses of the menu. */
    uint32_t menu_slot, menu_row, combining, player;
    uint16_t held;
    bool carry, amulet, chord, keys_shown;
    uint8_t page_before;
    uint16_t reversed;     /* steps for which left is right */
    int stage;
    Toasty toasty; /* the only one in use without a run */
} RunState;

typedef struct Randomizer Randomizer;
/* Only the changes made between steps by the multiworld. No connection,
 * player, text or server information crosses this boundary. */
typedef enum { IN_ITEM, IN_COUNT, IN_CHECKS, IN_CLEARS, IN_DEATH } InKind;
typedef void (*RunObserver)(void *context, InKind kind, uint32_t value, int place, const uint8_t *checks);
void randomizer_observe(Randomizer *r, RunObserver observe, void *context);
/* What the player changes beside the run, or beside the game as it is. */
typedef struct {
    Moves moves;
    Outfit outfit;
    bool toasty;
    int voice;            /* of Temple's opening, or -1 */
    /* Needed until randomizer_open is done. */
    const uint8_t *donor; /* the image that the voices come from */
    const struct Character *character; /* in place of Sub-Zero, or NULL */
    const struct Character *rival;     /* in place of Temple's Scorpion, or NULL */
    bool everywhere;                   /* an experiment: and of every other enemy (docs/soul-instances.md) */
    bool original_pools; /* preserve the first replay simulation contract */
    uint8_t training;
    bool independent;
    Lesson lesson;
} Extras;
/* `rom` is the clean image, which the caller keeps. Without options there is
 * no run, only the extras. NULL and a reason in `error` if the options don't
 * make a run. */
Randomizer *randomizer_open(const uint8_t *rom, const RunOptions *options, const Extras *extras, char *error, size_t size);
void randomizer_close(Randomizer *r);
/* The character as it lies in the game's memory. For tests. */
const struct Build *randomizer_build(const Randomizer *r);
const struct Build *randomizer_rival(const Randomizer *r); /* NULL if the game has its own */
const Plan *randomizer_plan(const Randomizer *r);
void run_new(const RunOptions *options, Progress *run);

/* A multiworld, between the stages and in them. An item of the server's comes
 * with the place where it lay, if that is in this world, or -1. Returns what
 * the news need (News.page), or -1 if the item is no news because it was
 * taken there before. */
int run_receive(Progress *run, const Plan *plan, Reward reward, int place);
/* What taking a pickup or clearing a stage does to the run, without the stage.
 * For tests. False if it was taken before. */
bool run_find(Progress *run, const Plan *plan, unsigned place);
/* Whether the stage can take an item now, which it can't in its menus and
 * between two lives. */
bool randomizer_ready(const Stage *stage);
int randomizer_receive(Stage *stage, Reward reward, int place);
void randomizer_received(Stage *stage, uint32_t count); /* Share.received */
/* Somebody else emptied these places, a bit each as in Progress. */
void run_empty(Progress *run, const uint8_t *collected);
void randomizer_empty(Stage *stage, const uint8_t *collected);
/* Stages that he cleared elsewhere, a bit each. */
void run_cleared(Progress *run, uint8_t stages);
void randomizer_cleared(Stage *stage, uint8_t stages);
/* The next moment on firm ground is his last. */
void randomizer_kill(Stage *stage);
bool run_enters(const Progress *run, const Plan *plan, int stage); /* whether the stage is open */
/* Enter a stage by the game's number. */
Stage *randomizer_play(Randomizer *r, const Progress *run, int stage);
/* The game from its start, or from its newest save. Only without a run. */
Stage *randomizer_tell_at(Randomizer *r, unsigned stage, unsigned retry, unsigned difficulty, CampaignSave *save, bool resume);
Stage *randomizer_tell(Randomizer *r, unsigned difficulty, CampaignSave *save, bool resume);
/* The image that its stages load from. */
const uint8_t *randomizer_image(const Randomizer *r, size_t *size);
/* TOASTY_WIDTH by TOASTY_HEIGHT texels, or NULL, and toasty_away. */
const uint32_t *randomizer_toasty(const Stage *stage, int *away);
/* NULL without a run. */
const RunState *run_state(const Stage *stage);
/* Whether a stage's own pickup still lies there. Also without a run. */
bool run_lies(const Stage *stage, unsigned place);

bool run_has(const Progress *run, unsigned place);
uint32_t run_keys(const Progress *run, const Plan *plan);
/* Places whose needs the run meets and that it hasn't found yet. */
unsigned run_open_places(const Progress *run, const Plan *plan, int stage);
#endif
