#include "actors.h"
extern Actor *fighter_create_from_selector(u16 kind, u16 variant, int unused, byte *base, int arg4);
extern void fighter_set_start_x(Actor *actor);
extern void animation_start_primary(short index);
extern u16 D_802ECE2A;
extern u16 field_800EED78, field_802909C0, field_802C1BF8;
extern byte *field_80291C10;
extern int field_802C0FF0, field_8009F748[];
void player_create_actor(void)
{
    Actor *actor;
    if (D_802ECE2A != field_800EED78 && (field_802909C0 != 6 || (field_802C1BF8 ^ 1) == 0))
        D_802ECE2A = field_800EED78;
    actor = fighter_create_from_selector(field_800EED78, 1, 0, field_80291C10, 0);
    actor->texture_copy = 0x20;
    actor->tag = 1;
    actor->layer = field_802C0FF0;
    player_actor = actor;
    actor->body_height = field_8009F748[4];
    fighter_set_start_x(player_actor);
    g_current_controller->actor = player_actor;
    animation_start_primary(0);
}
