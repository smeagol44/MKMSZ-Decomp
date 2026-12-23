#include "actors.h"

extern short *field_802E73E0[];
extern short field_8010BD00, field_800BF35C, field_80111EA0, field_802909C8, field_800EEB80;
extern u32 field_802C1844, field_802E72C0, field_802C1BA8, field_800C11AC;
extern Actor *second_fighter_actor;
extern u32 field_802C16C4, field_800C1334, scene_actors;
extern Actor *encounter_actor;
extern Controller *earth_boss;

void draw_clear_palette_first_color(int slot) { *field_802E73E0[slot] = 0; }

u32 pointer_from_biased_index(short index, u32 base)
{
    return base + index * 8 - 0x3FFC;
}

void actor_reset_render_words(void)
{
    field_8010BD00 = 0;
    field_800BF35C = 0;
    field_80111EA0 = 0;
    field_802909C8 = 0;
    field_800EEB80 = 0;
}

void actor_reset_player_words(void)
{
    field_802C1844 = 0;
    field_802E72C0 = 0;
    field_802C1BA8 = 0;
    field_800C11AC = 0;
    second_fighter_actor = 0;
    player_actor = 0;
    field_802C16C4 = 0;
    field_800C1334 = 0;
    scene_actors = 0;
}

void earth_boss_mirror(void)
{
    Actor *a = encounter_actor;
    Actor *p = player_actor;
    Controller *c;
    a->yaw ^= 0x800;
    a->render ^= 0x10;
    c = earth_boss;
    p->draw_priority ^= 0xFFFD;
    c->arg0 = 0u - c->arg0;
}
