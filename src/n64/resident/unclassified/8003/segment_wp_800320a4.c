#include "action_calls.h"
extern short D_802ECD80;
extern void actor_render_descriptor_bind(Actor *a, u32 *entry);
extern Controller *player_find_nearest_opponent(void);

void fighter_land_vertical_jump(void)
{
    u32 *p;
    Controller *c;
    u32 off;

    g_current_controller->action = 0x304;
    if (D_802ECD80)
        gameplay_sfx_wrapper(0xE9, 0, sfx_pan_from_view());
    else
        gameplay_sfx_wrapper((-(random_permille(500) != 0x8000) & 0x37) | 0x36, 0, sfx_pan_from_view());
    animation_select_stream(0, 0x16);
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
    g_current_controller->stream = (byte *)g_current_controller->args[6];
    animation_select_stream(0, 0x16);
    p = (u32 *)g_current_controller->stream;
    g_current_controller->stream = (byte *)(p + 1);
    off = *p;
    actor_render_descriptor_bind(g_current_controller->actor, (u32 *)(g_current_controller->actor->base + off));
    controller_wait(3);
    c = player_find_nearest_opponent();
    if (c && (c->trait_flags & 0x200))
        actor_face_opponent(g_current_controller->actor);
}
