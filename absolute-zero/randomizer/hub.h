#ifndef AZ_HUB_H
#define AZ_HUB_H
/* The Randomizer's own menus: a run and its stages, the choices for a new
 * one and the extras. Beside them S.O.U.L., where characters are imported and
 * managed. State only, as app/frontend.h: it opens nothing and draws nothing, and randomizer/desk.c carries out what it asks for.
 * Positions are on the logical 1280 x 720 canvas. */
#include "choices.h"

typedef enum { HUB_HOME, HUB_MAP, HUB_NEW, HUB_EXTRAS, HUB_REPLACE, HUB_TALE, HUB_ROSTER, HUB_SOUL } HubScreen;
typedef enum { HUB_UP, HUB_DOWN, HUB_LEFT, HUB_RIGHT, HUB_ACCEPT, HUB_BACK } HubNav;
typedef enum {
    HUB_NOTHING,
    HUB_CLOSE,  /* back to the main menu, from HUB_SOUL to its extras */
    HUB_BEGIN,  /* a new run from Hub.draft */
    HUB_ENTER,  /* play Hub.stage of the run */
    HUB_STORY,  /* the game as it is, with the extras. Hub.resume: go on from its save */
    HUB_SAVE,   /* the extras changed */
    HUB_LOOK,   /* read the installed characters again */
    HUB_IMAGE,  /* choose the other image */
    HUB_PACKAGE, /* choose a package */
    HUB_EXAMPLE, /* write one to begin with */
    HUB_FOLDER, /* show where the characters lie */
    HUB_LIST,   /* write down where everything is */
    HUB_SEED    /* a new seed into Hub.draft */
} HubRequest;

typedef struct {
    float x, y, w, h;
} HubBox;
typedef enum {
    ROW_CHOICE, ROW_SEED, ROW_BEGIN, ROW_CONTINUE, ROW_NEW, ROW_EXTRAS, ROW_STORY, ROW_ROSTER, ROW_LIST, ROW_BACK,
    ROW_REPLACE, ROW_RESUME, ROW_FRESH, ROW_MEMBER, ROW_IMAGE, ROW_PACKAGE, ROW_EXAMPLE, ROW_FOLDER
} HubItem;
typedef struct {
    HubItem item;
    int choice;          /* a Choice; of a ROW_MEMBER his place in the roster, or -1 for Sub-Zero */
    const char *section; /* a heading above the row */
} HubRow;

enum { HUB_ROWS = ROSTER_MOST + 5, HUB_VISIBLE = 10 };
typedef struct Hub {
    HubScreen screen, back; /* where the extras lead back to */
    HubScreen list;         /* where the characters lead back to: HUB_EXTRAS to choose one, HUB_SOUL to manage them */
    int from;               /* the row there */
    HubRow rows[HUB_ROWS];
    int count, selected, top;
    Choices draft;          /* for a new run, and the extras in use */
    /* The run. The menu only reads it. */
    bool have_run;
    Choices rules;
    Progress run;
    Plan plan;
    const char *saved;      /* stage of the story's newest save, or NULL */
    bool typing, fresh, resume; /* fresh: the first letter replaces the seed */
    int stage;              /* index into world_stages */
    char notice[192];
    bool good;
    HubRequest request;
    float shown, marker;
} Hub;

void hub_open(Hub *h);
/* The installed characters changed. */
void hub_roster(Hub *h, const Roster *roster);
/* Show this one, if their screen is open. */
void hub_seek(Hub *h, const char *id);
/* To the map if there is a run, else to the first screen. */
void hub_enter(Hub *h);
void hub_soul(Hub *h);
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
/* The character in the row, NULL for Sub-Zero and for other rows. */
const RosterMember *hub_member(const Hub *h, int row);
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
