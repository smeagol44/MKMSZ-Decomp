#include "effect_spawn.h"
#include "action_calls.h"

extern int D_800C244C, D_802909E8, D_802909F0, D_802C0FF4, D_802E8224;
extern signed char field_800A0320;
extern int mirror_frame_ticks, field_800A1604, field_80111DB8, field_802C0FA4;
extern int field_802C0FF0, field_802E7E08, field_800A0FC0[];
extern int actor_left_view(Actor *a, int margin);
extern u16 strike_test_contact_by_index(Actor *a, u16 index);
extern void model_run_xz_quads(void), model_run_xy_quads(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void texture_release(int id);

/* In the class-0x806 child the parent supplies eight words at +0x680.
 * Some of these offsets are pointer fields on other controllers. */
typedef struct {
    byte pad[0x680];
    u32 x, y, vx, vy, draw_offset_x, draw_offset_y, roll;
    int strike;
} Shot;
#define SHOT ((Shot *)g_current_controller)
#define ACTOR (g_current_controller->actor)

void grunt_shot_process(void)
{
    int texture;
    Actor *source = ACTOR;
    int kind = g_current_controller->args[0];
    int strike = SHOT->strike;
    int hit = 0x4000;
    int r, g, b, i;

    if (kind == 0x15)
        sfx_play_panned(0x126, 0, sfx_pan_from_view());
    if (kind == 0x17)
        sfx_play_panned(0x22B, 0, sfx_pan_from_view());
    else
        sfx_play_panned(0x22C, 0, sfx_pan_from_view());

    field_80111DB8 = g_current_controller->arg0;
    if (source->render & 0x10)
        field_80111DB8 = -field_80111DB8;
    field_800A1604 = 0;
    mirror_frame_ticks = 2;
    D_802C0FF4 = 4;
    D_800C244C = -8;
    D_802909E8 = 0x80;
    D_802E8224 = 6;
    field_802C0FA4 = ACTOR->z;
    g_current_controller->arg0 = ACTOR->x + ((u32)field_80111DB8 << 8);
    field_802E7E08 = (int)g_current_controller->arg1;
    g_current_controller->arg1 = (struct Pickup *)ACTOR->y;
    g_current_controller->args[0] = field_802C0FA4;

    if ((kind == 0x15) | (kind == 0x17)) {
        r = 0;
        g = 0x40;
        b = 0;
    } else if (kind == 0x16) {
        r = 0x40;
        g = 0x30;
        b = 0;
    } else {
        r = 0;
        g = 0;
        b = 0x40;
    }
    D_802909F0 = 0x18;
    g_current_controller->args[2] = r;
    g_current_controller->args[3] = g;
    g_current_controller->args[4] = b;
    controller_clone_alloc(0x15, model_run_xz_quads);
    controller_wait(1);
    D_802C0FF4 = 2;
    D_800C244C = -1;
    D_802909E8 = 0x80;
    D_802E8224 = 6;
    g_current_controller->arg0 = ACTOR->x + ((u32)field_80111DB8 << 8);
    g_current_controller->arg1 = (struct Pickup *)(ACTOR->y + ((u32)field_802E7E08 << 8));
    g_current_controller->args[0] = field_802C0FA4;
    g_current_controller->args[2] = r;
    g_current_controller->args[3] = g;
    g_current_controller->args[4] = b;
    controller_clone_alloc(0x15, model_run_xy_quads);

    spawn_effect_from_actor(kind, 6, 0x46, 90, 90, &texture, field_800A0FC0[kind]);
    ACTOR->y = ((ACTOR->y >> 8) + SHOT->y) << 8;
    ACTOR->draw_offset_y = SHOT->draw_offset_y;
    ACTOR->layer = field_802C0FF0;
    *(short *)&ACTOR->draw_priority = -1;
    if (g_current_controller->args[1] == 0x10) {
        ACTOR->velocity_x = -SHOT->vx;
        ACTOR->x = ((ACTOR->x >> 8) - SHOT->x) << 8;
        ACTOR->draw_offset_x = -SHOT->draw_offset_x;
        ACTOR->roll = -SHOT->roll;
    } else {
        ACTOR->velocity_x = SHOT->vx;
        ACTOR->x = ((ACTOR->x >> 8) + SHOT->x) << 8;
        ACTOR->draw_offset_x = SHOT->draw_offset_x;
        ACTOR->roll = SHOT->roll;
    }
    ACTOR->velocity_y = SHOT->vy;
    animation_select_stream(1, 6);
    do {
        animation_advance((byte *)ACTOR);
        for (i = 0; i < 2; i++) {
            if (hit == 0x4000)
                hit = strike_test_contact_by_index(ACTOR, strike);
            if (hit == 0x8000)
                goto impact;
            controller_wait(1);
        }
    } while (!*(byte *)&field_800A0320 && !actor_left_view(ACTOR, 200));
    goto release;

impact:
    if (kind == 0x16)
        sfx_stop_descriptor(0x127);
    if (kind == 0x18)
        sfx_play_panned(1, 0, sfx_pan_from_view());
    else
        sfx_play_panned(0x128, 0, sfx_pan_from_view());
    actor_clear_motion(ACTOR);
    animation_select_stream(1, 7);
    animation_play_phase(4);

release:
    texture_release(texture);
    actor_list_remove(ACTOR, &active_actors);
    controller_exit_current();
}
