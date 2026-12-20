#include "resource_calls.h"
#include "action_calls.h"

typedef struct {
    int x, y, field8, width, height, active, flags;
    byte pad1C[0x20];
} Trigger;

typedef struct {
    byte pad0[0x2C];
    int x, y, z;
    byte pad38[0x10];
} Region;

typedef struct {
    byte pad0[0x6F4];
    int arg[3];
} ControllerArgs;

extern u32 arena_bump_alloc(u32 size);
extern void arena_rewind(u32 payload);
extern short field_8009A8CC;
extern short field_800C255A;
extern void *field_80111528;
extern int field_80111E08[];
extern Region *field_80111FF8;
extern byte *field_80112008;
extern byte *field_802C0FA0;
extern byte *field_802C1998;
extern byte field_802C1B64;
extern byte *field_802C1BFC;
extern byte *field_802E7DC4;
extern byte field_800C2458[];
extern void func_8000D8DC(void);
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_800650EC(int x);
extern void func_8007F19C(int);
extern short g_stage_selector;
extern void pickup_presentation_spawn(void);
extern int raw_file_load(int id, void *dst);
extern Trigger *scene_trigger;
extern short field_802C1140;
extern Trigger *field_802E729C;

/* This process treats +0x6F4, +0x6F8 and +0x6FC as integer slots. */
#define ARG(i) (((ControllerArgs *)g_current_controller)->arg[i])

void overlay_prison_func_802ECE30(void)
{
    Controller *c;
    short id, slot, trigger, distance, step;

    id = ARG(0);
    slot = ARG(1);
    trigger = ARG(2);
    do {
        controller_wait(2);
        if ((player_actor->x >> 8) < (int)((u32)field_802E729C[slot].x - 203) || g_player_controller->field6B2)
            continue;
        c = controller_find_masked(2, 0xFFFF);
        if (c && (c->actor->x >> 8) <= field_802E729C[slot].x)
            continue;
        c = controller_find_masked(3, 0xFFFF);
        if (c && (c->actor->x >> 8) <= field_802E729C[slot].x)
            continue;
        if (!controller_find_masked(0x806, 0xFFFF))
            break;
    } while (1);

    if (id == 0xE || id == 0x4C) {
        controller_clone_alloc(0x15, func_8000D8DC);
        controller_wait(4);
        if (id == 0xE)
            arena_rewind((u32)field_802C1BFC);
        else
            arena_rewind((u32)field_802E7DC4);
        field_80112008 = (byte *)arena_bump_alloc(file_unpacked_size(0x8F));
        raw_file_load(0x8F, field_80112008);
        field_80111528 = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
        raw_file_load(0x8E, field_80111528);
        field_800C255A = 0;
        if (id == 0xE) {
            field_802C1140 = 2;
            g_stage_selector = 2;
        }
        if (id == 0x4C) {
            field_802C1140 = 8;
            g_stage_selector = 4;
        }
    }
    if (id == 0xE1) {
        field_802C1B64 = 1;
        field_802C1140 = 0;
        controller_wait(4);
        controller_clone_alloc(0x15, func_8000D8DC);
        controller_wait(4);
        arena_rewind((u32)field_80112008);
        field_802E7DC4 = (byte *)arena_bump_alloc(file_unpacked_size(0x22));
        raw_file_load(0x22, field_802E7DC4);
        field_800C255A = 0;
        field_802C1140 = 0;
        field_802C1B64 = 0;
    }
    if (id == 0x87) {
        if (field_8009A8CC) {
            controller_clone_alloc(0x15, func_8000D8DC);
            controller_wait(4);
            arena_rewind((u32)field_802C1998);
            field_802C0FA0 = (byte *)arena_bump_alloc(file_unpacked_size(0x90));
            raw_file_load(0x90, field_802C0FA0);
            field_80111528 = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
            raw_file_load(0x8E, field_80111528);
            field_800C255A = 0;
            field_8009A8CC = 0;
        }
        field_802C1140 = 0x40;
    }

    distance = 0;
    step = 0;
    func_80064C18(0x12B, 0, func_800650EC(field_80111FF8[id].x));
    do {
        if (distance >= 108) {
            field_800C2458[slot] = 0;
            scene_trigger[trigger].active = 0;
            field_80111E08[0] = 0;
        }
        step += 2;
        if (distance + step > 218)
            step = 218 - distance;
        field_80111FF8[id].z += (u32)step;
        distance += step;
        controller_wait(2);
    } while (distance != 218);
    func_8007F19C(0x6B);
    if (id == 0xE) {
        ARG(0) = 0xE1;
        ARG(1) = 0x11;
        ARG(2) = 4;
        controller_clone_alloc(0x15, overlay_prison_func_802ECE30);
    }
    if (id == 0xE1) {
        while (player_actor->x <= 0x25FA9B)
            controller_wait(2);
        field_800C2458[slot] = 1;
        field_802E729C[slot].x -= 101U;
        scene_trigger[5].active = 1;

        distance = 0;
        step = 0;
        func_80064C18(0x12B, 0, func_800650EC(field_80111FF8[id].x));
        do {
            step += 2;
            if (distance + step > 218)
                step = 218 - distance;
            field_80111FF8[id].z -= (u32)step;
            distance += step;
            controller_wait(2);
        } while (distance != 218);
        func_8007F19C(0x6B);
        field_802C1140 = 4;
        ARG(0) = 0x4C;
        ARG(1) = 0x12;
        ARG(2) = 6;
        controller_clone_alloc(0x15, overlay_prison_func_802ECE30);
        g_stage_selector = 3;
        controller_clone_alloc(0x15, pickup_presentation_spawn);
    }
    func_80028564();
}
