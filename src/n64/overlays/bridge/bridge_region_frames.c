#include "action_calls.h"

/* +0x0C is the translation reference for frames copied by 800382DC. */
typedef struct {
    int pad0[3];
    int baseX, baseY, baseZ;
    int pad18[5];
    int x, y, z;
    int pad38[3];
    int index;
} BridgeRegion;

extern BridgeRegion *scene_objects;
extern u16 field_802F2200;
extern short field_802F20A8[], field_802F20C0[];
extern short field_802F20FC[], field_802F2110[], field_802F2124[];

extern int scene_advance_frame(int id);
extern int scene_advance_from_source(int id, int other);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);

#define REGION(table) scene_objects[table[i]]
#define SET_BASE(table) {                    \
    REGION(table).index = 1;                 \
    REGION(table).baseX = REGION(table).x;   \
    REGION(table).baseY = REGION(table).y;   \
    REGION(table).baseZ = REGION(table).z;   \
}
#define DELTA(a, b) ((int)((u32)(a) - (b)))
#define DIST(a, b) (DELTA(a, b) >= 0 ? DELTA(a, b) : DELTA(b, a))
#define PLAY_START_SOUND(table, bit)         \
    if ((field_802F2200 & bit) && REGION(table).index == 1)\
        sfx_play_panned(0x206, 0, sfx_pan_at_world_x(REGION(table).x))

void bridge_animate_region_groups(void)
{
    int i, distance;

    /* Save frame-one positions before any region can advance. */
    for (i = 0; field_802F20A8[i] != -1; i++)
        SET_BASE(field_802F20A8);
    for (i = 0; field_802F20C0[i] != -1; i++)
        SET_BASE(field_802F20C0);
    for (i = 0; field_802F20FC[i] != -1; i++) {
        SET_BASE(field_802F20FC);
        SET_BASE(field_802F2110);
        SET_BASE(field_802F2124);
    }

    for (;;) {
        /* The first region in each list supplies the frames for its followers. */
        scene_advance_frame(0x90);
        scene_advance_frame(0x91);
        for (i = 1; field_802F20A8[i] != -1; i++) {
            if (REGION(field_802F20A8).index == 1) {
                distance = DIST(player_actor->x >> 8, REGION(field_802F20A8).x);
                if (distance < 512)
                    sfx_play_panned(0x222, 0, sfx_pan_at_world_x(REGION(field_802F20A8).x));
            }
            scene_advance_from_source(field_802F20A8[i], 0x90);
        }
        for (i = 1; field_802F20C0[i] != -1; i++)
            scene_advance_from_source(field_802F20C0[i], 0x91);

        /* A set bit starts a group. In-progress cycles finish even if cleared. */
        for (i = 0; field_802F20FC[i] != -1; i++) {
            PLAY_START_SOUND(field_802F20FC, 1);
            PLAY_START_SOUND(field_802F2110, 2);
            PLAY_START_SOUND(field_802F2124, 4);
            if (REGION(field_802F20FC).index > 1 || (field_802F2200 & 1))
                scene_advance_frame(field_802F20FC[i]);
            if (REGION(field_802F2110).index > 1 || (field_802F2200 & 2))
                scene_advance_from_source(field_802F2110[i], field_802F20FC[i]);
            if (REGION(field_802F2124).index > 1 || (field_802F2200 & 4))
                scene_advance_from_source(field_802F2124[i], field_802F20FC[i]);
        }
        controller_wait(2);
    }
}
