#ifndef MKMSZ_ENCOUNTER_POSE_H
#define MKMSZ_ENCOUNTER_POSE_H

#include "actors.h"

/* Partial object view for the encounter stream decoder and contact tests.
 * Only the first object's +44 word drives the coordinated step. Keep the
 * nine signed coefficient destinations contiguous for the bit reader. */
typedef struct {
    byte pad0[0x18];
    short matrix[9];
    byte pad2A[2];
    int x, y, z;
    byte pad38[0xC];
    int frame;
} EncounterPose;
typedef char check_encounter_pose[sizeof(EncounterPose) == 0x48 ? 1 : -1];

#endif
