#ifndef AZ_DESK_H
#define AZ_DESK_H
/* The Randomizer's side of the application: its files, the owner's images,
 * and games opened from the hub. The front end keeps one and passes on what
 * the player does there. */
#include "hub.h"
#include "hud.h"
#include "play.h"

typedef struct Desk {
    Hub hub;
    char *folder;        /* randomizer/ in the data folder, or NULL */
    char *characters;    /* characters/ there, without the last separator */
    Roster *roster;          /* what is installed */
    uint8_t *rom;        /* the clean image, once it is needed */
    Randomizer *engine;  /* of the game that was opened last */
    char *donor;         /* path of the other image */
    StageMap map;
    RunPicture picture;
    bool story;          /* the open game has no run */
    int entered;         /* its stage */
    bool cleared;        /* before it was entered */
    uint32_t kept;       /* steps when the run was last written */
    Progress written;
} Desk;

/* folder is the application's data folder, ending in a separator, or NULL. */
void desk_open(Desk *d, const char *folder);
void desk_close(Desk *d);
/* Read and check the files again and show the hub. */
void desk_enter(Desk *d);
/* The same for the characters. */
void desk_manage(Desk *d);
/* What the hub asked for: true if that opens a game, which is NULL after a
 * failure. The application answers HUB_CLOSE, HUB_IMAGE and
 * HUB_PACKAGE itself. */
bool desk_serve(Desk *d, HubRequest request, const char *rom, bool muted, Play **game);
/* The player chose a file or a folder for these: the other image, or a
 * character. */
void desk_import(Desk *d, const char *path);
/* The game is closed, as after an error if problem says so. */
void desk_return(Desk *d, const char *problem);
/* For the question whether to leave a game. */
const char *desk_leaving(const Desk *d);
#endif
