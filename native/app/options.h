#ifndef AURORA_OPTIONS_H
#define AURORA_OPTIONS_H
#include "platform.h"

typedef struct {
    Settings prefs;
    unsigned checkpoint, difficulty, stage;
    const char *log, *capture, *rom, *gpu, *menus;
    bool replay, compact, verify, duel, solo, temple, muted, campaign, tour, resume, demo, app;
} Options;

/* app is set when the choices lead to the main menu. */
bool options(int argc, char **argv, Options *o);
#endif
