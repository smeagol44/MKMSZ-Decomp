#ifndef AZ_HUB_H
#define AZ_HUB_H
/* The Randomizer's own menus: a run and its stages, the choices for a new
 * one, and the extras. State only, as app/frontend.h: it opens nothing and
 * draws nothing, and randomizer/desk.c carries out what it asks for.
 * Positions are on the logical 1280 x 720 canvas. */
#include "choices.h"

typedef enum { HUB_HOME, HUB_MAP, HUB_NEW, HUB_EXTRAS, HUB_REPLACE, HUB_TALE } HubScreen;
typedef enum { HUB_UP, HUB_DOWN, HUB_LEFT, HUB_RIGHT, HUB_ACCEPT, HUB_BACK } HubNav;
typedef enum {
    HUB_NOTHING,
    HUB_CLOSE,  /* back to the main menu */
    HUB_BEGIN,  /* a new run from Hub.draft */
    HUB_ENTER,  /* play Hub.stage of the run */
    HUB_STORY,  /* the game as it is, with the extras. Hub.resume: go on from its save */
    HUB_SAVE,   /* the extras changed */
    HUB_DONOR,  /* choose the other image */
    HUB_LIST,   /* write down where everything is */
    HUB_SEED    /* a new seed into Hub.draft */
} HubRequest;

typedef struct {
    float x, y, w, h;
} HubBox;
typedef enum {
    ROW_CHOICE, ROW_SEED, ROW_BEGIN, ROW_CONTINUE, ROW_NEW, ROW_EXTRAS, ROW_STORY, ROW_DONOR, ROW_LIST, ROW_BACK,
    ROW_REPLACE, ROW_RESUME, ROW_FRESH
} HubItem;
typedef struct {
    HubItem item;
    Choice choice;
    const char *section; /* a heading above the row */
} HubRow;

enum { HUB_ROWS = 24, HUB_VISIBLE = 10 };
typedef struct Hub {
    HubScreen screen, back; /* where the extras lead back to */
    HubRow rows[HUB_ROWS];
    int count, selected, top;
    Choices draft;          /* for a new run, and the extras in use */
    /* The run. The menu only reads it. */
    bool have_run;
    Choices rules;
    Progress run;
    Plan plan;
    const char *saved;      /* stage of the story's newest save, or NULL */
    bool have_donor, typing, fresh, resume; /* fresh: the first letter replaces the seed */
    int stage;              /* index into world_stages */
    char notice[192];
    bool good;
    HubRequest request;
    float shown, marker;
} Hub;

void hub_open(Hub *h);
/* To the map if there is a run, else to the first screen. */
void hub_enter(Hub *h);
void hub_nav(Hub *h, HubNav nav);
void hub_point(Hub *h, float x, float y, bool click);
void hub_wheel(Hub *h, int rows);
/* A letter for the seed, or 8 to take the last one back. */
void hub_type(Hub *h, char c);
void hub_say(Hub *h, const char *text, bool good);
void hub_tick(Hub *h, float seconds);
HubRequest hub_take(Hub *h);

#ifdef __cplusplus
extern "C" {
#endif
/* For the drawing. On the map the stages come first, then the rows. */
HubBox hub_box(const Hub *h, int row);
HubBox hub_card(int stage);
void hub_row_text(const Hub *h, int row, char *label, size_t label_size, char *value, size_t value_size);
const char *hub_note(const Hub *h);
bool hub_row_open(const Hub *h, int row);
bool hub_row_steps(const Hub *h, int row); /* left and right change it */
typedef struct {
    unsigned found, places, open; /* open: in reach and not found */
    unsigned keys, all_keys;
    bool cleared;
} StageCount;
StageCount hub_count(const Hub *h, int stage);
unsigned hub_found(const Hub *h);
#ifdef __cplusplus
}
#endif
#endif
