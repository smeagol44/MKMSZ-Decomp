#ifndef MKMSZ_STAGE_FALL_H
#define MKMSZ_STAGE_FALL_H

/* The four stage gates count successive eligible calls with a gap below
 * three. They test the count before incrementing it. Prison and Fortress
 * store the previous sample in a halfword, Earth and Temple use a word.
 * A mode below -1 bypasses the count, then becomes -1 for the resident
 * action. That mode skips the usual child and selects the other effect. */
enum {
    FALL_ALTERNATE_MODE = -1,
    FALL_STREAK_GAP = 3,
    FALL_SHORT_STREAK = 11,
    FALL_LONG_STREAK = 21
};

extern int field_802C0CE8;
extern void player_fall_transition(void);
#endif
