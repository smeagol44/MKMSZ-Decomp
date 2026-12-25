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
/* A fighter that the program can take from the Trilogy image keeps a note of
 * how the import left him. Somebody's own work is never overwritten or
 * deleted: it goes to the folder of kept packages, "characters-kept" beside
 * "characters". */
typedef struct {
    int fighter;  /* extract_id's index, or -1 for a package of another origin */
    bool changed; /* since the import. Also if that can't be told */
    bool older;   /* imported by a version whose packages were less complete */
    bool mergeable; /* it can be told what was changed */
} RosterOrigin;
typedef struct {
    SoulEntry file;         /* file.error: why it can't be played, or "" */
    unsigned pictures, sounds, guides;
    Guide guide[POWERS];    /* what his powers do, in the order of the powers */
    int width, height;      /* of the portrait, his stance */
    uint64_t key;           /* another one for another portrait */
    uint32_t portrait[PORTRAIT_SIDE * PORTRAIT_SIDE];
    RosterOrigin origin;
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

RosterOrigin roster_origin(const SoulEntry *file);
/* Whether there is something in it that an import can't bring back. */
#ifdef __cplusplus
extern "C"
#endif
bool roster_guarded(const RosterMember *member);
/* Those that roster_import would renew or merge. */
unsigned roster_older(const Roster *roster);

/* What an import did: characters that weren't there, older ones that are
 * renewed, older ones with their owner's changes in them that got everything
 * else new, and those that stay because that isn't possible. */
typedef struct {
    unsigned fresh, renewed, merged, stayed;
} RosterImport;
/* The fighters from the Trilogy image, into `folder`: the older ones of
 * `roster`, and if `missing` those that it doesn't have. False: the reason in
 * `error`; what was done until then is complete. */
bool roster_import(const Roster *roster, const uint8_t *donor, const char *folder, bool missing, RosterImport *done, char error[SOUL_REASON]);
enum { ROSTER_PATH = 1200 };
/* The same fighter as the import makes him, in place of this one. `kept` is
 * where this one went if he is guarded, or "". */
bool roster_renew(const RosterMember *member, const uint8_t *donor, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON]);
/* Out of the list. */
bool roster_remove(const RosterMember *member, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON]);
/* What the others do in the end: the finished package `made` goes to `to`, and
 * the character's present one, `old` or NULL, away. If a step fails, all is
 * where it was, and `made` is still the caller's. */
bool roster_exchange(const char *made, const char *to, const char *old, bool guarded, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON]);
/* Checks a .soul file or a package's folder and puts it into `folder` as one
 * file, in place of the character with the same id. */
bool roster_install(const char *path, const char *folder, char id[SOUL_ID], char kept[ROSTER_PATH], char error[SOUL_REASON]);
#endif
