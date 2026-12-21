#ifndef FORTRESS_LIFTS_H
#define FORTRESS_LIFTS_H

#include "action_calls.h"
#include "trigger_switch.h"

/* The coordinates at 0x2C..0x34 are words 5..7 of the current frame
 * copied by scene_reverse_from_source. The corresponding base is at 0x0C..0x14. */
typedef struct {
    int pad0[3];
    int base_x, base_y, base_z;
    int pad18[5];
    int x, y, z;
    byte pad38[12];
    int index;
} FortressRegion;

typedef struct {
    short floor, trigger, region;
    short top, bottom;
} Lift;

extern FortressRegion *field_80111FF8;
extern Trigger *field_802E729C;
extern Lift field_802F14E4[12];

#define LIFT(i) field_802F14E4[i]
#define LIFT_FLOOR(i) field_800C2568[LIFT(i).floor]
#define LIFT_TRIGGER(i) field_802E729C[LIFT(i).trigger]
#define LIFT_REGION(i) field_80111FF8[LIFT(i).region]

#endif
