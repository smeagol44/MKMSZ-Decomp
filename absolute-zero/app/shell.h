#ifndef AZ_SHELL_H
#define AZ_SHELL_H
#include "chime.h"
#include "decor.h"
#include "desk.h"
#include "frontend.h"
#include "options.h"
#include "play.h"
#include "picture.h"
#include <byward/devices.h>

/* Runs the front end in the window: input, file dialog, image check,
 * settings on disk and the hand-over to the game and back. */
typedef struct {
    Front front;
    Desk desk;            /* story, Randomizer, Archipelago and characters */
    Profile profile;      /* as saved */
    Settings *live;       /* with this launch's command-line choices */
    SDL_Window *window;
    Renderer *renderer;
    Devices devices;
    bool temporary;
    char *rom;            /* accepted image */
    Decor decor;          /* what the menus are drawn with */
    Chime chime;          /* and how they sound */
    bool muted, dialog, quit, failed, watch;
    bool hosted;          /* the game is a stage of a run */
    bool typing;          /* the system sends text */
    bool stopped;         /* the game itself reported an error */
    bool away;            /* another window has the focus */
    RosterMember *native;
    LocalPlayer local[2];
    ControlMap keys, other;      /* the player's own, for the session */
    int held;             /* direction kept pressed on the pad, or -1 */
    uint64_t repeat, clock;
} Shell;

void shell_open(Shell *s, SDL_Window *window, Renderer *renderer, Options *o, Profile *profile);
void shell_close(Shell *s);
/* Begin in the Randomizer's menus, if there is an image. */
void shell_randomizer(Shell *s);
/* Menus up to the end of the splash. NULL once the player exits, or with
 * failed set after an error. */
Play *shell_menu(Shell *s);
/* Back to the main menu. problem is NULL after a normal end. */
void shell_return(Shell *s, const char *problem);

/* While a game runs. The session owns the clock. */
bool shell_pauses(Shell *s, const SDL_Event *e);
void shell_pause(Shell *s, Play *game, bool pause);
/* Every event, so that the game can fall silent in the background. */
void shell_focus(Shell *s, Play *game, const SDL_Event *e);
void shell_event(Shell *s, const SDL_Event *e);
Request shell_step(Shell *s, Play *game);
void shell_keep(Shell *s, const Settings *before);

/* Draw every screen without the player's files and write one PNG each to
 * o->menus. An image, if o has one, gives them its emblem and medallion.
 * Developer and CI use. */
void viewer(Shell *s, const Options *o);
bool shell_tour(SDL_Window *window, Renderer *renderer, const Options *o);
#endif
