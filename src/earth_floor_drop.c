#include "action_calls.h"
#include "trigger_switch.h"
#include "target_access.h"
extern int D_802F5E30, D_802F5E34;
extern int actor_bottom_fixed(Actor *);
extern int actor_top_fixed(Actor *);
extern int field_8009A8E4, field_802C0FF0;
extern int field_80111E44[3];
extern void func_80035578(void), func_800604CC(void);
extern int palette_acquire(byte *, short, short);
extern byte *pickup_resources;
extern void player_set_horizontal_velocity(byte *, u32);

#define SELF g_current_controller
#define LEFT actor_left_fixed(player_actor)
#define RIGHT actor_right_fixed(player_actor)

void earth_player_floor_drop(void)
{
    int velocity, width, center, palette, frame, tick;
    Controller *child;

    SELF->action = 0x502;
    SELF->field654 = 0;
    gameplay_sfx_wrapper(0xDA, 0, 0x3F);
    while (player_actor->y < D_802F5E34 + 100000) {
        velocity = ((int)player_actor->field14 >> 7) + ((int)player_actor->field14 >> 8);
        if ((velocity > 0 && player_actor->x + velocity > D_802F5E30) ||
            (velocity < 0 && player_actor->x + velocity < D_802F5E30)) {
            player_actor->x = D_802F5E30;
            player_actor->field14 = 0;
        }
        animation_rate_advance();
        controller_wait(1);
    }
    player_actor->flags &= ~0x10;
    trigger_window.x_mode = 1;
    field_80111E44[0] = trigger_window.min_x = trigger_window.max_x = -0x198000;
    field_80111E44[1] = trigger_window.min_y = trigger_window.max_y = field_800C2568[20].field4 * 256 - field_8009A8E4;
    player_set_horizontal_velocity((byte *)player_actor, 0);
    if (player_actor->render & 0x10)
        player_actor->x = -0x198F00;
    else
        player_actor->x = -0x197100;
    player_actor->y = player_actor->field3C = -100000;
    player_actor->field38 = player_actor->x;
    animation_select_stream(0, 0x1E);
    SELF->stream += 8;
    animation_rate_init(2);
    while (player_actor->y < -40000) {
        animation_rate_advance();
        controller_wait(1);
    }
    player_actor->y = -40000;
    actor_clear_motion(player_actor);
    SELF->field6B2 = 1;
    player_actor->layer = field_802C0FF0 + 1;
    /* Word +6E4 briefly carries 18 before either stream selector. */
    SELF->stream = (byte *)18;
    /* The ROM calls the bounds helpers again on each comparison arm. */
    width = LEFT - RIGHT < 0 ? RIGHT - LEFT : LEFT - RIGHT;
    center = (LEFT + RIGHT) >> 1;
    if (player_actor->render & 0x10) {
        SELF->arg0 = center - (width >> 2) + 0x2800;
        SELF->records = (struct Pickup *)(center + (width >> 2) + 0x2800);
    } else {
        SELF->arg0 = center - (width >> 2) - 0x2800;
        SELF->records = (struct Pickup *)(center + (width >> 2) - 0x2800);
    }
    gameplay_sfx_wrapper(0xB1, 0, func_80064FA4());
    palette = palette_acquire(pickup_resources + 0x471C, 256, 0);
    if (palette > 0) {
        SELF->actor->palette = palette - 0x80;
        SELF->actor->base = pickup_resources;
        SELF->stream = pickup_resources + ((u32 *)pickup_resources)[8];
    } else {
        animation_select_stream(1, 8);
        SELF->stream += 0x1C;
    }
    animation_advance((byte *)SELF->actor);
    player_actor->step = 2000;
    for (frame = 2; frame < 6; frame++) {
        for (tick = 0; tick < 8; tick++) {
            if (player_actor->step == 2000 && player_actor->phase == 80000)
                player_actor->step = -8000;
            if (player_actor->step == (u32)-8000 && !player_actor->phase) {
                player_actor->step = 0;
                player_actor->phase = 0;
            }
            if ((frame == 2) & (tick == 0)) {
                SELF->args[3] = 18;
                SELF->args[2] = player_actor->z;
                SELF->args[0] = actor_top_fixed(player_actor);
                SELF->args[1] = actor_bottom_fixed(player_actor);
                child = controller_clone_alloc(0x15, func_800604CC);
                /* Preserve the unchecked write, including a zero clone result. */
                TARGET_AT(Actor *, child, 0x6E0) = player_actor;
            }
            controller_wait(1);
        }
    }
    func_80035578();
}
