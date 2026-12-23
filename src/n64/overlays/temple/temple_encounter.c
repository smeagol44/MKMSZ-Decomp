/* Temple: boss encounter. */
#include "actors.h"

typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern Region *scene_objects;
extern byte field_800B12DC[];
extern void effect_create_actor(int, byte *, int, int, int, int);
extern void controller_swap(Controller *a, Controller *b);
typedef struct {
    byte pad[0x12C];
    int field12C;
    int field130;
    byte pad134[4];
    int field138;
    int field13C;
    byte pad140[0x3BC];
    int field4FC;
} Stage729C;
extern Stage729C *D_802E729C;
extern byte D_801AE583[];
extern unsigned short g_stage_selector;

void temple_begin_boss_defeat(void)
{
    register Stage729C *s __asm__("$3") = D_802E729C;
    Actor *a;
    int x;
    s->field4FC -= 0x384;
    D_801AE583[0] = 1;
    s->field138 = 0x80;
    s->field13C = 0x40;
    a = g_current_controller->actor;
    x = a->x >> 8;
    if (a->render & 0x10)
        x -= 0x3A;
    else
        x += 0x3A;
    s->field12C = x;
    g_stage_selector = 4;
    D_802E729C->field130 = g_current_controller->actor->y >> 8;
}

/* The first request starts the owner. Reuse its actor as the template
 * for four duplicates, then swap the newest child with the owner. */
void temple_launch_five_effects(int index)
{
    Actor *template_actor;

    g_current_controller->actor = 0;
    effect_create_actor(3, field_800B12DC, ((u32)scene_objects[index].x << 8) - 0x8000, (u32)scene_objects[index].y << 8, 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    template_actor = g_current_controller->actor;
    effect_create_actor(3, field_800B12DC, ((u32)scene_objects[index].x << 8) + 0x4000, ((u32)scene_objects[index].y << 8) + 0xE00, 0, 0);
    g_current_controller->actor = template_actor;
    effect_create_actor(3, field_800B12DC, (u32)scene_objects[index].x << 8, ((u32)scene_objects[index].y << 8) + 0x1800, 0, 0);
    g_current_controller->actor = template_actor;
    effect_create_actor(3, field_800B12DC, ((u32)scene_objects[index].x << 8) - 0x4000, ((u32)scene_objects[index].y << 8) + 0xE00, 0, 0);
    g_current_controller->actor = template_actor;
    effect_create_actor(3, field_800B12DC, ((u32)scene_objects[index].x << 8) + 0x8000, (u32)scene_objects[index].y << 8, 0, 0);
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
}
