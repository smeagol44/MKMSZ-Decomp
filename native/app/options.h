#ifndef AURORA_OPTIONS_H
#define AURORA_OPTIONS_H
#include "platform.h"

typedef struct {
    Settings prefs;
    unsigned checkpoint, difficulty, stage;
    const char *log, *capture, *rom, *gpu;
    bool replay, compact, verify, duel, solo, temple, muted, campaign, tour, resume;
} Options;

bool options(int argc, char **argv, Options *o);
#endif
