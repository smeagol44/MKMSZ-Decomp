#ifndef BRIDGE_FLOOR_H
#define BRIDGE_FLOOR_H

#include "trigger_switch.h"

/* Extend the RecordB8 view for the moving floor. The scene stores
 * the step at +B4 and updates flags at +94 in this 0xB8-byte row. */
typedef struct {
    int x, y;
    byte pad8[8];
    short left;
    byte pad12[6];
    short right;
    byte pad1A[0x7A];
    u32 flags;
    byte pad98[0x1C];
    int step;
} BridgeFloor;

typedef char check_bridge_floor[sizeof(BridgeFloor) == sizeof(RecordB8) ? 1 : -1];
#define PLATFORM (((BridgeFloor *)field_800C2568)[31])

#endif
