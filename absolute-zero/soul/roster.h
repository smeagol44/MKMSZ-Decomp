#ifndef AZ_ROSTER_H
#define AZ_ROSTER_H
/* The characters that are installed: every package in one folder, read and
 * checked, with what a menu shows of them. */
#include "powers.h"
#include <byward/soul.h>
#include <stdbool.h>

enum { ROSTER_MOST = 64, PORTRAIT_SIDE = 128, GUIDE_TITLE = 48, GUIDE_TEXT = 100 };
typedef struct {
    char title[GUIDE_TITLE], command[GUIDE_TEXT];
} Guide;
typedef struct {
    SoulEntry file;         /* file.error: why it can't be played, or "" */
    unsigned pictures, sounds, guides;
    Guide guide[POWERS];    /* what his powers do, in the order of the powers */
    int width, height;      /* of the portrait, his stance */
    uint64_t key;           /* another one for another portrait */
    uint32_t portrait[PORTRAIT_SIDE * PORTRAIT_SIDE];
} RosterMember;
/* Those that can be played come first. */
typedef struct {
    RosterMember *member;
    unsigned count, ready;
} Roster;

/* A folder that isn't there has no characters in it. */
void roster_open(Roster *roster, const char *folder);
void roster_close(Roster *roster);
/* The place among those that can be played, or -1. */
int roster_find(const Roster *roster, const char *id);

/* Every fighter that the program can take from the Trilogy image and that
 * `roster` doesn't have yet, into `folder`. An installed one stays as it is,
 * because its owner may have changed it. Returns how many are new, or -1 and
 * the reason. */
int roster_import(const Roster *roster, const uint8_t *donor, const char *folder, char error[SOUL_REASON]);
/* Checks a .soul file or a package's folder and puts it into `folder` as one
 * file. `name` is what the character is called. */
bool roster_install(const char *path, const char *folder, char name[SOUL_ID], char error[SOUL_REASON]);
#endif
