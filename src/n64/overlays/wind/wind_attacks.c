#include "action_calls.h"
#include "wind_facing.h"

extern int *field_800AF340[];
extern void func_80028C68(void);
extern u16 strike_test_contact(int a, u16 b);
extern void animation_skip_phase(void);
extern void func_80064D08(int base, unsigned int n, int arg, int value);
extern void func_802F3698(int *vel, int target, int count);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);

void func_802F38E8(int *velocity, int target)
{
    Actor *actor = g_current_controller->actor;
    int i;
    int result;

    func_80028C68();
    func_80064D08(0x9C, 3, 0, func_80064FA4());
    animation_select_stream(1, 0xE);
    if (actor->x < g_player_controller->actor->x) {
        player_set_horizontal_velocity((byte *)actor, 0x120000);
        do {
            animation_advance((byte *)actor);
            for (i = 0; i < 3; i++) {
                func_802F3698(velocity, target, 1);
                result = strike_test_contact(field_800AF340[actor->field78][0x3C / 4], 0);
                if (result == 0x8000)
                    goto stop;
            }
        } while (actor->x < g_player_controller->actor->x + 0xC800);
    } else {
        player_set_horizontal_velocity((byte *)actor, -0x120000);
        do {
            animation_advance((byte *)actor);
            for (i = 0; i < 3; i++) {
                func_802F3698(velocity, target, 1);
                result = strike_test_contact(field_800AF340[actor->field78][0x3C / 4], 0);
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
    func_802F360C();
    animation_select_stream(1, 0);
}

extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void func_80064C18(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void func_802F4BB4(int *v);

void func_802F5290(u32 velocity, u32 floor)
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
            func_802F3698((int *)velocity, floor + 0x1400, 1);
        }
        animation_select_stream(1, 7);
        for (i = 0; i < 10; i++) {
            animation_advance((byte *)actor);
            func_802F3698((int *)velocity, floor + 0x1400, 1);
        }
    }
    func_80064C18(0x76, 0, 0x40);
    animation_select_stream(1, 0xB);
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        func_802F3698((int *)velocity, floor + 0x1400, 1);
    }
    if (actor->x < g_player_controller->actor->x)
        push = -0x110000;
    else
        push = 0x110000;
    func_80064C18(0x77, 0, 0x40);
    animation_select_stream(1, 0xC);
    g_current_controller->actor->flags |= 0x2000;
    g_current_controller->action = 0x117;
    for (i = 0; i < 50; i++) {
        if (result == 0x4000)
            result = strike_test_contact_by_index(g_current_controller->actor, 0xC);
        if (result == 0x8000)
            break;
        animation_advance((byte *)actor);
        func_802F3698((int *)velocity, floor + 0x1400, 1);
        func_802F4BB4(&push);
    }
    sfx_stop_descriptor(0x77);
    sfx_stop_descriptor(0x76);
    g_current_controller->actor->flags &= ~0x2000;
    g_current_controller->action = 0;
    animation_select_stream(1, 7);
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)actor);
        func_802F3698((int *)velocity, floor, 1);
    }
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        func_802F3698((int *)velocity, floor, 2);
    }
    animation_select_stream(1, 0);
}
