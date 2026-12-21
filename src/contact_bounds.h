#ifndef MKMSZ_CONTACT_BOUNDS_H
#define MKMSZ_CONTACT_BOUNDS_H

#include "actors.h"

/* Big-endian words in Y,X order. The inset works on the X bits modulo
 * 2^32. Callers select the coordinate unit and narrow the width to s16. */
typedef struct {
    u32 y, x;
} ContactPointYX;

/* Per-face normals and anchor points. Only XY participates in the
 * projected containment test, even when the input Z values differ. */
typedef struct {
    short normal[6][4];
    int point[6][4];
} ContactHull;

/* The four pose readers select a part before passing this same record
 * to the shared overlap test. Two callers select adjacent 0x18 records. */
typedef struct {
    int part;
    int x0, y0, x1, y1;
    int x_when_unflipped;
} EncounterRegion;
typedef char check_encounter_region[sizeof(EncounterRegion) == 0x18 ? 1 : -1];

enum {
    STRIKE_INSET_X = 1,
    STRIKE_BYPASS_STANDING_BLOCK = 2
};

void contact_inset_horizontal(ContactPointYX *left, ContactPointYX *right, short width, u32 flags);
int contact_hull_contains_xy(int *pos, ContactHull *hull);
int player_overlaps_encounter_region(EncounterRegion *region, int x, int y);
int linked_block_input_test(void);
int strike_test_input_block(short *variant, int flags);
int strike_test_action_block(Controller *target, short *variant, u16 flags);

int strike_overlaps_encounter_region(short *rect, int x1, int x2, int y, int height);
int earth_process_pose_strike(short *rect);
int encounter_process_pose_strike(short *rect);

#endif
