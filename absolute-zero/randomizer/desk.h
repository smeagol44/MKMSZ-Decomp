#ifndef AZ_DESK_H
#define AZ_DESK_H
/* What stands behind the hub: the choices of the ways to play and their files,
 * the characters, the owner's images, the sessions on Archipelago servers, and
 * the games opened from there. The front end keeps one and passes on what the
 * player does there. */
#include "hub.h"
#include "hud.h"
#include "play.h"

typedef struct Desk {
    Hub hub;
    char *home;          /* the data folder, or NULL */
    char *folder;        /* randomizer/ there */
    char *characters;    /* characters/ there, without the last separator */
    Roster *roster;          /* what is installed */
    uint8_t *rom;        /* the clean image, once it is needed */
    Randomizer *engine;  /* of the game that was opened last */
    char *donor;         /* active Trilogy resources or a legacy path */
    char *original;      /* last known donor, for regeneration only */
    HubRequest waiting;  /* for that image: HUB_AGAIN, HUB_UPDATE or HUB_NOTHING */
    StageMap map;
    RunPicture picture;
    bool story;          /* the open game has no run */
    Lobby lobby;         /* Archipelago */
    bool warned;         /* that its session can't be saved */
    Stage *live;         /* the open stage, while it is of a session there */
    int entered;         /* its stage */
    bool cleared;        /* before it was entered */
    uint32_t kept;       /* steps when the run was last written */
    Progress written;
} Desk;

/* folder is the application's data folder, ending in a separator, or NULL. */
bool desk_install(Desk *d, const char *path);
void desk_open(Desk *d, const char *folder);
void desk_close(Desk *d);
/* Read and check the files again and show the hub from this door. */
void desk_enter(Desk *d, HubScreen door);
/* The player goes out through the door again. False: he stays, because his
 * session can't be saved. The hub tells him, and the second time he may. */
bool desk_outside(Desk *d);
/* For every picture, in the menus as well as during a game: what goes between
 * the servers and here. */
void desk_poll(Desk *d);
/* The story as its choices are, from Hub.resume on. While they are all the
 * original's it is the plain campaign, without anything of the Randomizer.
 * NULL after a failure. */
Play *desk_tell(Desk *d, const char *rom, bool muted);
/* What the hub asked for: true if that opens a game, which is NULL after a
 * failure. The application answers HUB_CLOSE, HUB_STORY,
 * HUB_IMAGE and HUB_PACKAGE itself. */
bool desk_serve(Desk *d, HubRequest request, const char *rom, bool muted, Play **game);
/* The player chose a file or a folder for these: the other image, or a
 * character. */
void desk_import(Desk *d, const char *path);
/* The run's stage is closed, as after an error if problem says so. */
void desk_return(Desk *d, const char *problem);
#endif
