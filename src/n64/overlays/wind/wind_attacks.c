#include "action_calls.h"
#include "wind_facing.h"

extern int *strike_lists_by_kind[];
extern void sfx_play_player_2_or_1d(void);
extern u16 strike_query(int a, u16 b);
extern void animation_skip_phase(void);
extern void sfx_play_random_sound(int base, unsigned int n, int arg, int value);
extern void wind_boss_hover(int *vel, int target, int count);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);

void wind_boss_dash(int *velocity, int target)
{
    Actor *actor = g_current_controller->actor;
    int i;
    int result;

    sfx_play_player_2_or_1d();
    sfx_play_random_sound(0x9C, 3, 0, sfx_pan_from_view());
    animation_select_stream(1, 0xE);
    if (actor->x < g_player_controller->actor->x) {
        player_set_horizontal_velocity((byte *)actor, 0x120000);
        do {
            animation_advance((byte *)actor);
            for (i = 0; i < 3; i++) {
                wind_boss_hover(velocity, target, 1);
                result = strike_query(strike_lists_by_kind[actor->kind][0x3C / 4], 0);
                if (result == 0x8000)
                    goto stop;
            }
        } while (actor->x < g_player_controller->actor->x + 0xC800);
    } else {
        player_set_horizontal_velocity((byte *)actor, -0x120000);
        do {
            animation_advance((byte *)actor);
            for (i = 0; i < 3; i++) {
                wind_boss_hover(velocity, target, 1);
                result = strike_query(strike_lists_by_kind[actor->kind][0x3C / 4], 0);
                if (result == 0x8000)
                    goto stop;
            }
        } while (actor->x > g_player_controller->actor->x - 0xC800);
    }
stop:
    if (result == 0x8000) {
        player_set_horizontal_velocity((byte *)actor, 0);
        animation_select_second_phase(0x4F);
        animation_skip_phase();
        animation_advance((byte *)actor);
        controller_wait(30);
    }
    player_set_horizontal_velocity((byte *)actor, 0);
    animation_select_second_phase(0x4F);
    animation_play_phase(3);
    wind_boss_face_player();
    animation_select_stream(1, 0);
}

extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void wind_decay_player_push(int *v);

void wind_boss_push_answer(u32 velocity, u32 floor)
{
    u16 action = g_player_controller->action;
    Actor *actor = g_current_controller->actor;
    int i;
    int push;
    int result = 0x4000;

    if ((action != 0x1A) & (action != 0x20)) {
        animation_select_stream(1, 6);
        for (i = 0; i < 3; i++) {
            animation_advance((byte *)actor);
            wind_boss_hover((int *)velocity, floor + 0x1400, 1);
        }
        animation_select_stream(1, 7);
        for (i = 0; i < 10; i++) {
            animation_advance((byte *)actor);
            wind_boss_hover((int *)velocity, floor + 0x1400, 1);
        }
    }
    sfx_play_panned(0x76, 0, 0x40);
    animation_select_stream(1, 0xB);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        wind_boss_hover((int *)velocity, floor + 0x1400, 1);
    }
    if (actor->x < g_player_controller->actor->x)
        push = -0x110000;
    else
        push = 0x110000;
    sfx_play_panned(0x77, 0, 0x40);
    animation_select_stream(1, 0xC);
    g_current_controller->actor->flags |= 0x2000;
    g_current_controller->action = 0x117;
    for (i = 0; i < 50; i++) {
        if (result == 0x4000)
            result = strike_test_contact_by_index(g_current_controller->actor, 0xC);
        if (result == 0x8000)
            break;
        animation_advance((byte *)actor);
        wind_boss_hover((int *)velocity, floor + 0x1400, 1);
        wind_decay_player_push(&push);
    }
    sfx_stop_descriptor(0x77);
    sfx_stop_descriptor(0x76);
    g_current_controller->actor->flags &= ~0x2000;
    g_current_controller->action = 0;
    animation_select_stream(1, 7);
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)actor);
        wind_boss_hover((int *)velocity, floor, 1);
    }
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        wind_boss_hover((int *)velocity, floor, 2);
    }
    animation_select_stream(1, 0);
}
