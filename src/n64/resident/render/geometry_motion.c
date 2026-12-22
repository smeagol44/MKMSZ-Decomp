#include "action_calls.h"

typedef struct { u32 x, y, z; } Position;
typedef struct {
    Position origin;
    byte padC[0x88];
    u32 flags;
    byte pad98[0x1C];
    u32 delta;
} Floor;
typedef struct {
    Position origin;
    byte padC[0x30];
} Wall;
typedef struct {
    byte pad0[0x2C];
    Position origin;
    byte pad38[0x10];
} Region;

extern Floor *scene_floors;
extern Wall *scene_blocks;
extern Region *scene_objects;

#define SAVE(table, list, copy) { \
    for (i = 0; (n = list[i]) != -1; i++) { \
        copy[i].x = table[n].origin.x; \
        copy[i].y = table[n].origin.y; \
        copy[i].z = table[n].origin.z; \
    } \
}
#define APPLY(table, list, copy, extra) { \
    for (i = 0; (n = list[i]) != -1; i++) { \
        table[n].origin.x = copy[i].x + x; \
        table[n].origin.y = copy[i].y + previous; \
        table[n].origin.z = copy[i].z + z; \
        extra \
    } \
}
#define SET_FLOOR \
    scene_floors[n].delta = delta; \
    scene_floors[n].flags |= 0x77;

void geometry_group_follow_offset(void)
{
    Position floors[4], regions[8], walls[1];
    short *floorList = (short *)g_current_controller->args[2];
    short *regionList = (short *)g_current_controller->args[1];
    short *wallList = (short *)g_current_controller->args[3];
    int i, n;
    u32 x, y, z, delta;
    register u32 previous __asm__("$16");

    SAVE(scene_floors, floorList, floors);
    SAVE(scene_blocks, wallList, walls);
    SAVE(scene_objects, regionList, regions);
    /* First delta uses the resumed s0. Subsequent passes use the last Y. */
    __asm__("" : "=r"(previous));
    for (;;) {
        x = g_current_controller->arg0;
        y = (u32)g_current_controller->records;
        z = g_current_controller->args[0];
        delta = y - previous;
        previous = y;
        APPLY(scene_objects, regionList, regions, );
        APPLY(scene_floors, floorList, floors, SET_FLOOR);
        APPLY(scene_blocks, wallList, walls, );
        controller_wait(2);
    }
}
