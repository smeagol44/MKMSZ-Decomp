#include "resource_calls.h"
#include "scene_trigger.h"
#include "action_calls.h"

extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern void controller_remove_masked(u16, u16);
extern short earth_802F5E22;
extern short field_800C255A, field_802F5C2C[];
extern int field_800EEC1C;
extern byte *field_801AE470;
extern u32 field_802E72C4;
extern byte field_802F5E20[];
extern void func_8000D8DC(void), func_80039564(void), func_802EDF50(void);
extern int raw_file_load(int, void *);
extern Trigger *scene_trigger;

typedef struct {
    byte pad0[0x30];
    int field30;
    byte pad34[0x10];
    int field44;
    byte pad48[0x38];
} Record80;
extern Record80 field_802F5C98, field_802F5D18;

typedef struct {
    byte pad0[4];
    short *index;
    byte pad8[0x40];
} Record48;
typedef struct { u16 x, y, z; } Vertex;
typedef char check_vertex[sizeof(Vertex) == 6 ? 1 : -1];
typedef char check_record48[sizeof(Record48) == 0x48 ? 1 : -1];
extern Record48 *field_80111FF8;
extern Vertex **field_800BF28C;

void earth_start_flying_monk_encounter(void)
{
    int id, i, step;
    short *index;

    /* The trigger word lies at +0x14 of the twelfth 0x3C-byte record. */
    controller_remove_masked(0x70, 0xFFFF);
    scene_trigger[11].active = 1;
    id = field_802F5C2C[0];
    index = field_80111FF8[id].index;
    field_800BF28C[id][*index].x = 0x2A;
    while ((int)player_actor->phase < 0)
        controller_wait(2);
    index = field_80111FF8[id].index;
    step = 0x30;
    for (i = 0; i < 3; i++) {
        field_800BF28C[id][*index].x += step;
        controller_wait(2);
    }
    while (g_player_controller->action != 0x303) {
        if (!g_player_controller->field654) {
            field_800EEC1C = 0;
            controller_exit_current();
        }
        controller_wait(2);
    }
    if (!earth_802F5E22) {
        controller_clone_alloc(0x15, func_8000D8DC);
        controller_wait(4);
        arena_rewind((u32)field_801AE470);
        field_802E72C4 = arena_bump_alloc(file_unpacked_size(0x24));
        raw_file_load(0x24, (void *)field_802E72C4);
        field_802F5C98.field30 = 0x7FF0FFFF;
        field_800C255A = 0;
        field_802F5C98.field44 = 0;
        g_current_controller->arg0 = (int)&field_802F5C98;
        controller_clone_alloc(0x15, func_80039564);
        field_802F5D18.field30 = 0x7FF0FFFF;
        field_802F5D18.field44 = 0;
        g_current_controller->arg0 = (int)&field_802F5D18;
        controller_clone_alloc(0x15, func_80039564);
        /* +0x6F8 carries an argument word here, not a pickup pointer. */
        g_current_controller->arg0 = 1;
        g_current_controller->args[0] = -0x600;
        g_current_controller->records = (struct Pickup *)0xFFFA991C;
        g_current_controller->args[1] = 0x6400;
        controller_clone_alloc(0x50, func_802EDF50);
        *(short *)field_802F5E20 = 0;
        field_800EEC1C = 0;
        while (controller_find_masked(0x50, 0xFFFF))
            controller_wait(2);
        controller_wait(180);
        controller_clone_alloc(0x15, func_8000D8DC);
        controller_wait(4);
        arena_rewind(field_802E72C4);
        field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
        raw_file_load(0x88, field_801AE470);
        field_800C255A = 0;
        *(short *)field_802F5E20 = 1;
    }
    earth_802F5E22 = 1;
    controller_exit_current();
}
