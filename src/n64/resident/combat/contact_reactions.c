#include "action_calls.h"
#include "restart.h"

extern void func_80053028(int, int, int, int), func_800579D4(void), sfx_play_panned(int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern int field_802C0FF0;
extern void animation_play_primary(u16, short), func_8003B150(void), func_8004F6A0(void);

extern void hit_blood_start(void), func_8005EDD4(void);
extern int random_uniform(unsigned int), random_spread(int);

void func_8004F468(void)
{
    short mode = g_current_controller->args[7];
    Actor *actor = g_current_controller->actor;
    /* Only live between the mode branch and the last launch. */
    register Controller *controller __asm__("$2");
    int speed;
    int vertical;
    short i;
    /* No reads or writes between the outgoing arguments and saved s0. */
    byte unused[0x20];

    func_80053028(2, 0, 0, 0);
    if (mode == 1) {
        sfx_play_panned(0x130, 0, sfx_pan_from_view());
    } else {
        sfx_play_panned(0xB9, 0, sfx_pan_from_view());
        sfx_play_panned(0xA8, 0, sfx_pan_from_view());
    }
    func_800579D4();
    if (mode == 0)
        speed = 0x73333;
    else
        speed = 0x56666;
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, speed);
    else
        player_set_horizontal_velocity((byte *)actor, -speed);
    if (!mode) {
        g_current_controller->stream = (byte *)(actor->render & 0x10 ? 0x4000 : 0x8000);
        g_current_controller->args[6] = actor->x;
        g_current_controller->args[7] = actor->y;
        g_current_controller->arg0 = g_current_controller->actor->z;
        controller_clone_alloc(0x15, hit_blood_start);
    } else {
        for (i = 0; i < 4; i++) {
            g_current_controller->stream = (byte *)(actor->render & 0x10 ? 0x4000 : 0x8000);
            g_current_controller->args[6] = actor->x;
            g_current_controller->args[7] = actor->y;
            g_current_controller->arg0 = actor->z;
            g_current_controller->records = (struct Pickup *)((u32)random_uniform(7) << 16);
            g_current_controller->args[0] = (u32)random_spread(5) << 16;
            controller_clone_alloc(0x15, func_8005EDD4);
        }
    }
    if (mode == 1) {
        vertical = -0xB47AE;
        controller = g_current_controller;
    } else {
        vertical = -0xC3851;
        controller = g_current_controller;
    }
    controller->args[4] = 0;
    actor_run_airborne_motion(controller->actor, 13, vertical, 0x8EE1, 4, 30);
    fighter_land_hard();
}

void func_8004F7F8(void)
{
    /* The contact routine passes its current frame via controller +0x718. */
    short frame = g_current_controller->args[7];
    Actor *actor = g_current_controller->actor;

    func_80053028(2, 0, 0, 0);
    sfx_play_panned(0x131, 0, sfx_pan_from_view());
    func_800579D4();
    if (frame < 13) {
        if (actor->render & 0x10)
            player_set_horizontal_velocity((byte *)actor, 0x39999);
        else
            player_set_horizontal_velocity((byte *)actor, -0x39999);
        g_current_controller->arg0 = 4;
        g_current_controller->records = 0;
    } else {
        player_set_horizontal_velocity((byte *)actor, 0);
        g_current_controller->arg0 = 1;
        if (!g_current_controller->field654)
            g_current_controller->records = (struct Pickup *)8;
        else
            g_current_controller->records = (struct Pickup *)2;
    }
    controller_clone_alloc(0x15, func_8004F6A0);
    animation_play_primary(6, 32);
    if (!g_current_controller->field654) {
        player_actor->layer = field_802C0FF0 + 1;
        g_current_controller->args[3] = 18;
        g_current_controller->args[2] = player_actor->z;
        g_current_controller->arg0 = actor_left_fixed(player_actor);
        g_current_controller->records = (struct Pickup *)actor_right_fixed(player_actor);
        g_current_controller->args[0] = actor_top_fixed(player_actor);
        g_current_controller->args[1] = actor_bottom_fixed(player_actor);
        controller_clone_alloc(0x15, spawn_contact_burst);
        RESUME_WITH_TARGET(func_8003B150);
    }
    if (frame >= 13) {
        if (actor->render & 0x10)
            player_set_horizontal_velocity((byte *)actor, 0x39999);
        else
            player_set_horizontal_velocity((byte *)actor, -0x39999);
        animation_play_primary(6, 32);
    }
    action_exit(actor);
}
