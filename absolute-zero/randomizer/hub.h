#ifndef AZ_HUB_H
#define AZ_HUB_H
/* The menus of the ways to play, each with its own character and settings:
 * the story, the Randomizer with a run, its stages and the rules of a new one,
 * and Archipelago with its sessions on a server. Beside them S.O.U.L., where
 * characters are imported and managed for all of them. State only, as
 * app/frontend.h: it opens nothing and draws nothing, and randomizer/desk.c
 * carries out what it asks for.
 * Positions are on the logical 1280 x 720 canvas. */
#include "choices.h"
#include "lobby.h"

typedef enum {
    HUB_HOME, /* the Randomizer */
    HUB_TALE, /* the story */
    HUB_SOUL,
    HUB_NET,  /* Archipelago */
    /* The four above are doors: the front end leads there, and back from there. */
    HUB_MAP,
    HUB_NEW,
    HUB_RULES,
    HUB_REPLACE,
    HUB_SETTINGS, /* of the story or the Randomizer */
    HUB_ROSTER,   /* to choose who plays, or from S.O.U.L. to manage them */
    HUB_IMPORT,
    HUB_MEMBER,   /* one of them, to delete or to import again */
    HUB_SURE,     /* before something of the player's goes */
    HUB_JOIN,     /* a server where he wasn't yet, or from HUB_ROOM another address */
    HUB_WAIT,     /* on the way there */
    HUB_SEATS,    /* his sessions */
    HUB_SEAT,     /* one of them */
    HUB_ROOM,     /* the open one: its server and the other players */
    HUB_HINTS,
    HUB_TALK,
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
    HUB_CACHED,
    HUB_IMAGE,  /* choose the other image */
    HUB_PACKAGE, /* choose a package */
    HUB_EXAMPLE, /* write one to begin with */
    HUB_DELETE,  /* hub_target */
    HUB_AGAIN,   /* import hub_target again */
    HUB_UPDATE,  /* import again whoever an older version imported */
    HUB_FOLDER, /* show where the characters lie */
    HUB_LIST,   /* write down where everything is */
    HUB_SEED,   /* a new seed into Hub.draft */
    HUB_CONNECT, /* to Hub.server, as Hub.name */
    HUB_SIT,     /* go on with the session Hub.seat */
    HUB_LEAVE,   /* the open one */
    HUB_FORGET,  /* delete the session Hub.seat */
    HUB_MOVE,    /* the open one is at Hub.server now */
    HUB_RETRY,   /* connect again now */
    HUB_SAY,     /* Hub.say to everybody */
    HUB_ASK,     /* where Hub.wanted is */
    HUB_MARK,    /* the hint in the row has the status Hub.mark */
    HUB_RELEASE, HUB_COLLECT,
    HUB_PLAIN,   /* only asked about: go on without encryption */
    HUB_DEATH    /* DeathLink on or off */
} HubRequest;

typedef struct {
    float x, y, w, h;
} HubBox;
typedef enum {
    ROW_CHOICE, ROW_SEED, ROW_BEGIN, ROW_CONTINUE, ROW_NEW, ROW_RULES, ROW_SETTINGS, ROW_ROSTER, ROW_LIST, ROW_BACK,
    ROW_REPLACE, ROW_RESUME, ROW_FRESH, ROW_SLOT, ROW_MEMBER, ROW_IMPORT, ROW_CACHED, ROW_IMAGE, ROW_PACKAGE, ROW_EXAMPLE, ROW_FOLDER,
    ROW_AGAIN, ROW_DELETE, ROW_UPDATE,
    ROW_SIT, ROW_JOIN, ROW_SEATS, ROW_SEAT, ROW_TEXT, ROW_CONNECT, ROW_ROOM, ROW_RETRY, ROW_HINTS, ROW_TALK, ROW_ASK, ROW_HINT,
    ROW_RELEASE, ROW_COLLECT, ROW_DEATH, ROW_PLAIN
} HubItem;
/* What can be typed. */
typedef enum { FIELD_SEED, FIELD_SERVER, FIELD_NAME, FIELD_PASSWORD, FIELD_SAY } HubField;
typedef struct {
    HubItem item;
    int choice;          /* a Choice; of a ROW_MEMBER his place in the roster, or -1 for Sub-Zero;
                          * a HubField, or the number of a session or a hint */
    const char *section; /* a heading above the row */
} HubRow;

enum { HUB_HINTS_MOST = 200, HUB_ROWS = (ROSTER_MOST > HUB_HINTS_MOST ? ROSTER_MOST : HUB_HINTS_MOST) + 5, HUB_VISIBLE = 10,
       HUB_LINES = 17, /* of the messages */
       HUB_SAYS = AP_NAME * 3, STORY_SLOTS = 2 };
typedef struct Hub {
    HubScreen screen;
    bool installed; /* optional local Trilogy resources */
    HubScreen up[HUB_SCREENS]; /* where each leads back to */
    int last[HUB_SCREENS];     /* and the row there */
    bool story;                /* the settings and the character are the story's */
    bool linked;               /* or Archipelago's, and the run is of the open session */
    HubRow rows[HUB_ROWS];
    int count, selected, top;
    int target;             /* his place in the roster, or -1 */
    HubRequest sure;        /* what HUB_SURE asks about */
    Choices draft;          /* for a new run, and the Randomizer's settings in use */
    Choices tale;           /* the story's. Of a run's rules it has the difficulty */
    Choices parked;         /* those of the story in the other save slot */
    Choices net;            /* Archipelago's */
    /* Archipelago. The menu only reads the lobby. */
    const Lobby *lobby;
    int seat;               /* one of its sessions */
    char server[SEAT_SERVER], name[AP_NAME], password[AP_NAME], say[HUB_SAYS];
    char state[AP_TEXT];    /* of the connection, in words */
    int wanted;             /* a Reward to ask for */
    int hint, mark;         /* one of the client's hints and an ApHintStatus */
    unsigned back;          /* lines that the messages are scrolled back */
    HubField field;         /* the one that is typed */
    /* The run. The menu only reads it. */
    bool have_run;
    Choices rules;
    Progress run;
    Plan plan;
    const char *saved[STORY_SLOTS]; /* stage of the story's newest save, or NULL */
    int slot;
    bool typing, fresh, resume; /* fresh: the first letter replaces the seed */
    int stage;              /* index into world_stages */
    char notice[AP_TEXT];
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
bool hub_point(Hub *h, float x, float y, bool click, bool *back);
void hub_wheel(Hub *h, int rows);
/* A byte of the text that is typed, or 8 to take the last letter back. */
void hub_type(Hub *h, char c);
void hub_paste(Hub *h, const char *text);
/* The lobby may have changed. */
void hub_refresh(Hub *h);
/* To the stages of the open session. */
void hub_sit(Hub *h);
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
    bool cleared, locked;
} StageCount;
StageCount hub_count(const Hub *h, int stage);
unsigned hub_found(const Hub *h);
bool hub_online(const Hub *h);
/* The hint in the row, or NULL. */
const ApHint *hub_hint(const Hub *h, int row);
/* hub_note with what it takes numbers and names for: the price of a hint, or
 * "Lies at Fire: Two Bars in the world of Ana". */
void hub_detail(const Hub *h, char *text, size_t size);
#ifdef __cplusplus
}
#endif
#endif
