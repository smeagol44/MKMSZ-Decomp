#include "action_calls.h"
#include "trigger_switch.h"

typedef struct {
    byte pad0[0xC];
    int base_x, base_y, base_z;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int field44;
} WindRegion;
typedef struct {
    short index, arg;
} RegionPair;

extern WindRegion *field_80111FF8;
extern int *field_802C0FA8;
extern RegionPair field_802F5F24[], field_802F5F38[], field_802F5F4C[], field_802F5F60[];
extern RegionPair field_802F5F74[], field_802F5F88[], field_802F5F9C[], field_802F5FB0[];
extern RegionPair field_802F5FC4[], field_802F5FD8[];
extern int func_80015FD8(int limit);
extern int scene_advance_frame(int id);
extern int scene_advance_from_source(int id, int other);
extern void func_80064C18(int slot, int arg, int value);

#define REGION(j) field_80111FF8[pairs[j].index]
#define SHAKE_REGIONS()                                                        \
    for (j = 0; pairs[j].index != -1; j++) {                                   \
        REGION(j).x = REGION(j).base_x + func_80015FD8(2);                    \
        REGION(j).y = REGION(j).base_y + func_80015FD8(2);                    \
        REGION(j).z = REGION(j).base_z + func_80015FD8(2);                    \
    }

void func_802EFEC8(void)
{
    /* Stock leaves 0x80 bytes between the outgoing arguments and saves. */
    byte unused[0x80];
    u32 i;  /* The extended waits increment a word and compare it signed. */
    int j, step;
    int platform;
    RegionPair *pairs;
    Trigger *trigger = (Trigger *)g_current_controller->args[7];

    switch (g_current_controller->args[6]) {
    case 0: pairs = field_802F5F24; platform = 5; break;
    case 1: pairs = field_802F5F38; platform = 4; break;
    case 2: pairs = field_802F5F4C; platform = 14; break;
    case 3: pairs = field_802F5F60; platform = 42; break;
    case 4: pairs = field_802F5F74; platform = 43; break;
    case 5: pairs = field_802F5F88; platform = 44; break;
    case 6: pairs = field_802F5F9C; platform = 45; break;
    case 7: pairs = field_802F5FB0; platform = 46; break;
    case 8: pairs = field_802F5FC4; platform = 47; break;
    case 9: pairs = field_802F5FD8; platform = 48; break;
    default:
        /* Removes this process and switches to the scheduler. */
        controller_exit_current();
        break;
    }
    for (j = 0; pairs[j].index != -1; j++) {
        REGION(j).base_x = REGION(j).x;
        REGION(j).base_y = REGION(j).y;
        REGION(j).base_z = REGION(j).z;
    }
    func_80064C18(0x69, 0, 0x40);
    for (j = 0; pairs[j].index != -1; j++)
        REGION(j).field44 = 1;
    func_80064C18(0x6A, 0, 0x40);
    if (g_current_controller->args[6] == 0) {
        for (i = 0; (int)i < 30; i++) {
            SHAKE_REGIONS()
            controller_wait(4);
        }
    } else if ((platform == 42) | (platform == 14)) {
        i = 1;
        if (platform == 14) {
            do {
                if ((player_actor->x >> 8) < field_800C2568[14].field0 + field_800C2568[14].field10 - 32) {
                    trigger->active = 1;
                    controller_exit_current();
                }
                SHAKE_REGIONS()
                controller_wait(4);
            } while ((int)i++ < 30 || (player_actor->x >> 8) < field_800C2568[14].field0 + field_800C2568[14].field18 + 32);
            field_802C0FA8[0x4B8 / 4] = 0;
        } else {
            do {
                if ((player_actor->x >> 8) < field_800C2568[42].field0 + field_800C2568[42].field10 - 32) {
                    trigger->active = 1;
                    controller_exit_current();
                }
                SHAKE_REGIONS()
                controller_wait(4);
            } while ((int)i++ < 30 || (player_actor->x >> 8) < field_800C2568[42].field0 + field_800C2568[42].field18 + 32);
        }
    } else {
        for (i = 0; (int)i < 30; i++) {
            SHAKE_REGIONS()
            controller_wait(4);
        }
    }
    func_80064C18(0x6B, 0, 0x40);
    step = 0;
    if (g_current_controller->args[6] == 0) {
        for (i = 0; (int)i < 43; i++) {
            for (j = 0; pairs[j].index != -1; j++)
                scene_advance_frame(pairs[j].index);
            field_800C2568[platform].field4 += step;
            step += 42;
            controller_wait(2);
        }
    } else {
        for (i = 0; (int)i < 43; i++) {
            for (j = 0; pairs[j].index != -1; j++)
                scene_advance_from_source(pairs[j].index, pairs[j].arg);
            field_800C2568[platform].field4 += step;
            step += 42;
            controller_wait(2);
        }
    }
    func_80064C18(0x6B, 0, 0x40);
    step = 16;
    for (i = 0; (int)i < 45; i++) {
        for (j = 0; pairs[j].index != -1; j++)
            REGION(j).y += step;
        step += 4;
        controller_wait(2);
    }
    controller_exit_current();
}
