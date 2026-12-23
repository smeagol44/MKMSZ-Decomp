#include "actors.h"
extern void controller_wait(int);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern Controller *player_find_nearest_opponent(void);
extern void actor_face_opponent(Actor *);
extern void actor_restore_normal_input(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern int random_permille(int);
extern short D_802ECD80;

void fighter_land_directional_jump(void)
{
    Controller *c;
    int sound;
    g_current_controller->action = 0x304;
    c = player_find_nearest_opponent();
    if (c && (c->trait_flags & 0x200)) actor_face_opponent(g_current_controller->actor);
    if (D_802ECD80) gameplay_sfx_wrapper(0xE9, 0, sfx_pan_from_view());
    else {
        sound = (-(random_permille(500) != 0x8000) & 0x37) | 0x36;
        gameplay_sfx_wrapper(sound, 0, sfx_pan_from_view());
    }
    animation_select_stream(0, 0x1A);
    actor_restore_normal_input();
    animation_advance((byte *)g_current_controller->actor);
    controller_wait(3);
}
