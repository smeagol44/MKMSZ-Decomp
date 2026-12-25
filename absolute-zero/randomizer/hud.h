#ifndef AZ_HUD_H
#define AZ_HUD_H
/* What a run shows beside and over its stage: the page of the inventory, the
 * minimap and what was just found. Taken from the stage after a step; the
 * drawing in hud_draw.cpp sees nothing else. */
#include "choices.h"
#include "map.h"

typedef enum { MARK_ITEM, MARK_KEY, MARK_ENEMY, MARK_PLAYER } MarkKind;
typedef struct {
    MarkKind kind;
    float column, row;
} Mark;
enum { MARKS = 40, MESSAGES = 3 };
typedef enum { LINK_NONE, LINK_THERE, LINK_AWAY } HudLink;
typedef struct RunPicture {
    const StageMap *map; /* NULL: not shown */
    Mark marks[MARKS];   /* the player is the last one */
    unsigned mark_count;
    const uint32_t *toasty; /* his picture, while he is there */
    int toasty_away;     /* pixels of the game's to the right */
    bool run;            /* the rest belongs to a run */
    unsigned page;
    bool filled[BOXES + 1];
    char items[SLOTS][24];
    bool finds_powers;   /* they are among the things to find */
    unsigned powers, sparks;
    char stage[16];
    unsigned found, places;
    char keys[3][24];    /* that belong here and were found */
    unsigned key_count;
    char message[MESSAGES][128]; /* the latest first */
    float age[MESSAGES];        /* in seconds, below MESSAGE_TIME */
    unsigned message_count;
    HudLink link; /* the connection of a multiworld */
} RunPicture;
#define MESSAGE_TIME 5.f

void hud_take(RunPicture *picture, const Stage *stage, const Plan *plan, const uint8_t *rom, const StageMap *map, const Choices *choices);
/* "Fire: Two Bars", as the messages and the menu name a reward. */
void reward_text(const Plan *plan, Reward reward, unsigned number, char *text, size_t size);
#endif
