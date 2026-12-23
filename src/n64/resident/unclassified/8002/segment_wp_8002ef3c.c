#include "actors.h"
extern Actor *fighter_create_from_selector(u16 kind, u16 variant, int unused, byte *base, int arg4);
extern void fighter_set_start_x(Actor *actor);
extern void animation_start_primary(short index);
extern u16 D_802ECE2A;
extern u16 field_800EED78, field_802909C0, field_802C1BF8;
extern byte *player_package;
extern int front_layer, body_height_by_kind[];
void player_create_actor(void)
{
    Actor *actor;
    if (D_802ECE2A != field_800EED78 && (field_802909C0 != 6 || (field_802C1BF8 ^ 1) == 0))
        D_802ECE2A = field_800EED78;
    actor = fighter_create_from_selector(field_800EED78, 1, 0, player_package, 0);
    actor->texture_copy = 0x20;
    actor->tag = 1;
    actor->layer = front_layer;
    player_actor = actor;
    actor->body_height = body_height_by_kind[4];
    fighter_set_start_x(player_actor);
    g_current_controller->actor = player_actor;
    animation_start_primary(0);
}
