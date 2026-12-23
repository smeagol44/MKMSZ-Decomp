#ifndef MKMSZ_ENCOUNTER_POSE_H
#define MKMSZ_ENCOUNTER_POSE_H

#include "contact_bounds.h"

/* Partial object view for the encounter stream decoder and contact tests.
 * Only the first object's +44 word drives the coordinated step. Keep the
 * nine signed coefficient destinations contiguous for the bit reader. */
typedef struct {
    byte pad0[0x18];
    short matrix[9];
    byte pad2A[2];
    int x, y, z;
    short flags;
    byte pad3A[0xA];
    int frame;
} EncounterPose;
typedef char check_encounter_pose[sizeof(EncounterPose) == 0x48 ? 1 : -1];

/* Earth, the shared encounter path and the Bridge-specific path.
 * Each has its own active table even where the step logic is shared. */
extern EncounterPose *earth_boss_pose, *prison_bridge_boss_pose, *bridge_boss_pose;

/* Snap a scaled part offset down to a multiple of 256 before applying
 * it to an actor position. Negative inputs use the target signed shift. */
#define POSE_OFFSET(value, factor) ((u32)((int)((u32)(value) * (factor)) >> 8) << 8)

int encounter_pose_step_forward(void);
int encounter_pose_step_reverse(void);
int encounter_play_turn(void);
int earth_test_pose_region(EncounterRegion *region);
int encounter_test_pose_region(EncounterRegion *region, short force);
/* The next entry is scoped to overlay_bridge. */
int bridge_test_pose_region(EncounterRegion *region, short force);
/* This swap is resident even though its callers are on Bridge. */
void bridge_swap_encounter_parts(void);

#endif
