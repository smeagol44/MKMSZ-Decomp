#include "actors.h"
void actor_clear_motion(Actor *a);
void actor_face_opponent(Actor *actor);
void fighter_land_directional_jump(void);
extern Controller *player_find_nearest_opponent(void);
extern void sfx_play_player_2_or_1d(void);
extern void fighter_show_in_front(void);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern u16 player_poll_air_strike(int, int, int, int, int);
extern u16 fighter_hang_or_land(Actor *, int);
extern void fighter_fall_to_floor(Actor *);

void player_somersault_punch(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *c = player_find_nearest_opponent();
    int d;
    if (c) {
#define ABS(x) ((x) < 0 ? -(x) : (x))
        if (ABS(c->actor->x - g_player_controller->actor->x) < 0x19000 || (c->trait_flags & 0x200))
            actor_face_opponent(actor);
    }
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    g_current_controller->strike_index = 12;
    g_current_controller->action = 0x201;
    g_current_controller->args[2] = 4;
    if (player_poll_air_strike(12, 16, 3, 0x7851, 0x18) == 0x8000) {
        g_current_controller->action = 0x60C;
        actor_clear_motion(actor);
        if (fighter_hang_or_land(actor, 8) == 0x4000) {
            g_current_controller->field68C = 0;
            actor->acceleration_y = 0xB47A;
            fighter_fall_to_floor(actor);
        }
    }
    g_current_controller->action = 0x60C;
    fighter_land_directional_jump();
}
