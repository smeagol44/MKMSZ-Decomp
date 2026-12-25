#ifndef AZ_HUB_H
#define AZ_HUB_H
/* The menus of the two ways to play, each with its own character and
 * settings: the story, and the Randomizer with a run, its stages and the rules
 * of a new one. Beside them S.O.U.L., where characters are imported and
 * managed for both. State only, as app/frontend.h: it opens nothing and draws
 * nothing, and randomizer/desk.c carries out what it asks for.
 * Positions are on the logical 1280 x 720 canvas. */
#include "choices.h"

typedef enum {
    HUB_HOME, /* the Randomizer */
    HUB_TALE, /* the story */
    HUB_SOUL,
    /* The three above are doors: the front end leads there, and back from there. */
    HUB_MAP,
    HUB_NEW,
    HUB_RULES,
    HUB_REPLACE,
    HUB_SETTINGS, /* of the story or the Randomizer */
    HUB_ROSTER,   /* to choose who plays, or from S.O.U.L. to manage them */
    HUB_IMPORT,
    HUB_MEMBER,   /* one of them, to delete or to import again */
    HUB_SURE,     /* before something of the player's goes */
    HUB_SCREENS
} HubScreen;
typedef enum { HUB_UP, HUB_DOWN, HUB_LEFT, HUB_RIGHT, HUB_ACCEPT, HUB_BACK } HubNav;
typedef enum {
    HUB_NOTHING,
    HUB_CLOSE,  /* back to where the front end came from */
    HUB_BEGIN,  /* a new run from Hub.draft */
    HUB_ENTER,  /* play Hub.stage of the run */
    HUB_STORY,  /* play the story. Hub.resume: go on from its save */
    HUB_SAVE,   /* the choices of this way to play changed */
    HUB_LOOK,   /* read the installed characters again */
    HUB_IMAGE,  /* choose the other image */
    HUB_PACKAGE, /* choose a package */
    HUB_EXAMPLE, /* write one to begin with */
    HUB_DELETE,  /* hub_target */
    HUB_AGAIN,   /* import hub_target again */
    HUB_UPDATE,  /* import again whoever an older version imported */
    HUB_FOLDER, /* show where the characters lie */
    HUB_LIST,   /* write down where everything is */
    HUB_SEED    /* a new seed into Hub.draft */
} HubRequest;

typedef struct {
    float x, y, w, h;
} HubBox;
typedef enum {
    ROW_CHOICE, ROW_SEED, ROW_BEGIN, ROW_CONTINUE, ROW_NEW, ROW_RULES, ROW_SETTINGS, ROW_ROSTER, ROW_LIST, ROW_BACK,
    ROW_REPLACE, ROW_RESUME, ROW_FRESH, ROW_SLOT, ROW_MEMBER, ROW_IMPORT, ROW_IMAGE, ROW_PACKAGE, ROW_EXAMPLE, ROW_FOLDER,
    ROW_AGAIN, ROW_DELETE, ROW_UPDATE
} HubItem;
typedef struct {
    HubItem item;
    int choice;          /* a Choice; of a ROW_MEMBER his place in the roster, or -1 for Sub-Zero */
    const char *section; /* a heading above the row */
} HubRow;

enum { HUB_ROWS = ROSTER_MOST + 5, HUB_VISIBLE = 10, STORY_SLOTS = 2 };
typedef struct Hub {
    HubScreen screen;
    HubScreen up[HUB_SCREENS]; /* where each leads back to */
    int last[HUB_SCREENS];     /* and the row there */
    bool story;                /* the settings and the character are the story's */
    HubRow rows[HUB_ROWS];
    int count, selected, top;
    int target;             /* his place in the roster, or -1 */
    HubRequest sure;        /* what HUB_SURE asks about */
    Choices draft;          /* for a new run, and the Randomizer's settings in use */
    Choices tale;           /* the story's. Of a run's rules it has the difficulty */
    Choices parked;         /* those of the story in the other save slot */
    /* The run. The menu only reads it. */
    bool have_run;
    Choices rules;
    Progress run;
    Plan plan;
    const char *saved[STORY_SLOTS]; /* stage of the story's newest save, or NULL */
    int slot;
    bool typing, fresh, resume; /* fresh: the first letter replaces the seed */
    int stage;              /* index into world_stages */
    char notice[192];
    bool good;
    HubRequest request;
    float shown, settled; /* 0 to 1, and seconds since another row was chosen */
    int seen;
} Hub;

void hub_open(Hub *h);
void hub_swap(Hub *h); /* to the story in the other save slot */
/* The installed characters changed. */
void hub_roster(Hub *h, const Roster *roster);
/* Show this one, if their screen is open. */
void hub_seek(Hub *h, const char *id);
/* Through a door, or straight to the map of the run. */
void hub_enter(Hub *h, HubScreen screen);
/* A file that the player offers is a character here. */
bool hub_imports(const Hub *h);
void hub_nav(Hub *h, HubNav nav);
/* Whether something lies there. */
bool hub_point(Hub *h, float x, float y, bool click);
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
bool hub_scrolls(const Hub *h);
bool hub_manages(const Hub *h); /* the characters, instead of choosing one */
/* The character that HUB_MEMBER is about, or NULL. */
const RosterMember *hub_target(const Hub *h);
/* What a deletion changes beside the package, or "". */
const char *hub_loss(const Hub *h);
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
