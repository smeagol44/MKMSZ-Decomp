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

enum {
    STRIKE_INSET_X = 1,
    STRIKE_BYPASS_STANDING_BLOCK = 2
};

void contact_inset_horizontal(ContactPointYX *left, ContactPointYX *right, short width, u32 flags);
int contact_hull_contains_xy(int *pos, ContactHull *hull);
int player_overlaps_encounter_region(int *region, int x, int y);
int linked_block_input_test(void);
int strike_test_input_block(short *variant, int flags);
int strike_test_action_block(Controller *target, short *variant, u16 flags);

#endif
