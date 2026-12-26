#ifndef AZ_FRONTEND_H
#define AZ_FRONTEND_H
#include "hub.h"
#include "gallery.h"
#include "player_yaml.h"
#include "settings.h"

/* Everything outside the game itself: choosing the image, the menus, the
 * engine splash and the pause menu. This is state only. It opens no window,
 * reads no game data and answers with requests that app/shell.c carries out.
 * Positions are on the renderer's logical 1280 x 720 canvas. */
typedef enum {
    SCREEN_ROM,
    SCREEN_BROWSE,
    SCREEN_MAIN,
    SCREEN_PLAY,
    SCREEN_EXTRAS, SCREEN_VERSUS, SCREEN_SELECT,
    SCREEN_REPLAYS,
    SCREEN_YAML,
    SCREEN_YAML_GAME,
    SCREEN_YAML_TRAPS,
    SCREEN_YAML_COMMON,
    SCREEN_OPTIONS,
    SCREEN_HUB, /* the menus of Story, Randomizer, Archipelago and S.O.U.L. (randomizer/hub.h) */
    SCREEN_PAGE, /* one for each Page of settings.h, in its order */
    SCREEN_CONTROLS = SCREEN_PAGE + PAGE_CONTROLS,
    SCREEN_BINDS = SCREEN_PAGE + PAGE_COUNT,
    SCREEN_PAUSE,
    SCREEN_LEAVE,
    SCREEN_SPLASH,
    SCREEN_GAME,
    SCREEN_COUNT
} Screen;
typedef enum { NAV_UP, NAV_DOWN, NAV_LEFT, NAV_RIGHT, NAV_ACCEPT, NAV_BACK, NAV_MENU } Nav;
typedef enum {
    REQUEST_NONE,
    REQUEST_DIALOG,  /* open the system's file dialog */
    REQUEST_READ_PLAYER,
    REQUEST_EXPORT_PLAYER,
    REQUEST_PLAYERS_FOLDER,
    REQUEST_WATCH, REQUEST_REPLAYS_FOLDER,
    REQUEST_DIAGNOSTICS,
    REQUEST_IMPORT,  /* Front.path is offered as a character */
    REQUEST_CHECK,   /* check Front.path, answer with front_checked */
    REQUEST_SETTING, /* Front.setting has a new value in Front.prefs */
    REQUEST_SELECT, REQUEST_RULES, REQUEST_DEVICE,
    REQUEST_CONTROLS, /* keys or buttons were assigned, or all of a page reset */
    REQUEST_LOAD,    /* open the game while the splash covers it */
    REQUEST_START,
    REQUEST_RESUME,
    REQUEST_SAVE_REPLAY,
    REQUEST_TITLE, /* give up the running game */
    REQUEST_EXIT
} Request;
typedef enum { INPUT_KEYBOARD, INPUT_MOUSE, INPUT_PAD } InputKind;
/* What the last input should sound like. */
typedef enum { CUE_NONE, CUE_MOVE, CUE_PICK, CUE_BACK, CUE_COUNT } Cue;

typedef enum {
    ITEM_BROWSE,
    ITEM_EXIT,
    ITEM_PLAY,
    ITEM_VERSUS, ITEM_SELECT, ITEM_RULE, ITEM_STANDARD, ITEM_REMATCH, ITEM_RULES, ITEM_CHANGE,
    ITEM_TRAINING, ITEM_LESSON, ITEM_DROP, ITEM_QUICK, ITEM_DEFAULT_TRAINING, ITEM_NATIVE_MOVES,
    ITEM_STORY,
    ITEM_RANDOMIZER,
    ITEM_ARCHIPELAGO,
    ITEM_EXTRAS,
    ITEM_SOUL, ITEM_REPLAYS,
    ITEM_YAML, ITEM_FIELD, ITEM_PRESET, ITEM_GROUP, ITEM_READ_PLAYER, ITEM_EXPORT_PLAYER, ITEM_PLAYERS_FOLDER,
    ITEM_OPTIONS,
    ITEM_DEVICE, ITEM_CONTROLS,
    ITEM_PAGE,
    ITEM_BINDS,
    ITEM_BIND,
    ITEM_DEFAULTS,
    ITEM_SETTING,
    ITEM_ROM,
    ITEM_TRILOGY,
    ITEM_DIAGNOSTICS,
    ITEM_BACK,
    ITEM_RESUME,
    ITEM_SAVE_REPLAY,
    ITEM_TITLE
} Item;
typedef struct {
    Item item;
    Setting setting;  /* for ITEM_SETTING */
    const char *label;
    int number;       /* the Page or the Bind */
    char value[48];   /* empty if the row only does something */
    char button[24];  /* for ITEM_BIND, beside the key in value */
    bool steps;       /* left and right change the value */
} Row;
typedef struct {
    char *name, *path; /* path is NULL for the list of places */
    bool folder;
} Entry;
typedef struct {
    float x, y, w, h;
} Box;

enum { ROW_LIMIT = 24, LIST_VISIBLE = 9 };
typedef struct {
    Lesson lesson;
    unsigned hero, enemy; /* native row, then installed roster row */
    unsigned item, hits, xp, occupied;
    bool active, drop, reset, moves, second_moves;
} PracticeMenu;

typedef struct Front {
    PracticeMenu practice;
    bool versus, ready[2];
    unsigned result, score[2];
    Item after;
    const RosterMember *portrait[2];
    char device[2][48];
    int device_slot, device_step;
    bool second_bindings;
    Screen screen, next;
    Screen behind;    /* where Options returns to */
    Screen reader;    /* where Controls returns to */
    Screen picker;    /* where the list of files returns to */
    bool trilogy;     /* target of the Options installer */
    bool packages;    /* that list shows characters and no images */
    bool leaving, checking, hover, first, loaded, asked;
    Gallery gallery;
    Row rows[ROW_LIMIT];
    int count, selected, top;
    int last[SCREEN_COUNT];
    Entry *entries;
    int entry_count;
    char *folder; /* folder on show, or NULL for the list of places */
    char *path;
    Hub *hub;
    PlayerSheet *player;
    int preset;
    bool editing, replace;
    size_t caret;
    char draft[PLAYER_LINE];
    HubScreen door;   /* the one that leads to SCREEN_HUB */
    const char *leave_label, *leave_text; /* for the running game, or NULL */
    char notice[192];
    bool good; /* the notice is no complaint */
    float waiting; /* seconds left for a key or button to assign, 0 if none */
    SDL_Gamepad *pad; /* in use, only for the names of its buttons */
    Settings *prefs;
    Setting setting;
    Request request;
    InputKind input;
    const char *accept, *back; /* names on the pad in use */
    int check_frames;
    Cue cue;
    const struct Decor *decor; /* NULL for plain colors */
    /* Presentation. All but the last are 0 to 1. */
    float shown, brand, backdrop, splash, curtain;
    float settled; /* seconds since another row was chosen */
    bool picked;   /* the chosen row leads on, and blinks until it does */
    double time, splash_time;
} Front;

/* The hub must outlive the front end. notice may be NULL. */
void front_open(Front *f, Settings *prefs, Hub *hub, bool have_rom, const char *notice);
void front_close(Front *f);
void front_text(Front *f, const char *text);
bool front_edit_key(Front *f, const SDL_KeyboardEvent *key);
void player_file(Front *f, Request request, const char *folder);
void front_nav(Front *f, Nav nav);
void front_point(Front *f, float x, float y, bool click);
void front_wheel(Front *f, int rows);
/* While waiting: a key or a button for the selected row. PAD_NONE or
 * SDL_SCANCODE_UNKNOWN gives up. */
void front_assign(Front *f, bool on_pad, int code);
/* A file from a drop or a dialog. */
void front_offer(Front *f, const char *path);
/* The system dialog failed: use the built-in list instead. */
void front_browse(Front *f);
void front_checked(Front *f, const char *problem);
/* The game could not be opened, or stopped. Show why on the main menu or
 * the ROM screen. */
void front_failed(Front *f, Screen screen, const char *problem);
void front_pause(Front *f);
void front_menu(Front *f);
void front_versus(Front *f, Item action);
void front_fighter(Front *f, unsigned side, Nav nav);
/* The hub as it is, one step back from its doors, and from there into a run's
 * stage at once or into the story behind the splash. */
void front_hub(Front *f);
void front_outside(Front *f);
void front_game(Front *f);
void front_story(Front *f);
void front_refresh(Front *f);
Request front_take(Front *f);
Cue front_cue(Front *f);
void front_tick(Front *f, float seconds);
/* What the drawing in C++ asks for. */
#ifdef __cplusplus
extern "C" {
#endif
bool front_editor(const Front *f);
Box front_box(const Front *f, int row);
int front_rows(const Front *f);
/* What the selected row leads to, or "". */
const char *front_note(const Front *f);
#ifdef __cplusplus
}
#endif
#endif
