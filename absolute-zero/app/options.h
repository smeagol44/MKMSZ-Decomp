#ifndef AZ_OPTIONS_H
#define AZ_OPTIONS_H
#include "settings.h"
#include <byward/lettering.h>

typedef struct {
    Settings prefs;
    unsigned checkpoint, difficulty, stage, at;
    const char *log, *capture, *rom, *gpu, *menus;
    int width, height; /* of the window, 0 for the usual size */
    bool replay, verify, duel, solo, temple, muted, campaign, tour, resume, demo, app, randomizer;
    LetterSource letters;
} Options;

/* app is set when the choices lead to the main menu. */
bool options(int argc, char **argv, Options *o);
#endif
