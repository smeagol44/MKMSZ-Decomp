#include "action_calls.h"
#include "target_access.h"
#include "trigger_switch.h"

extern byte *field_801AE714;
extern short view_limits_locked, fortress_force_mirror;
extern int fortress_mirror_x;
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern int find_floor_by_span(int, int, int);
extern void actor_sample_floor_y(Actor *);
extern void controller_remove_masked(u16, u16);
extern void player_set_horizontal_velocity(byte *, u32);
extern void sfx_play_random_kind_sound(int, int, int, int, int), sfx_play_panned(int, int, int);
extern void fortress_run_mirrored_effects(void), reaction_thrown_into_background(void), camera_shake_one_tick(void);

#define SELF g_current_controller
#define OWN TARGET_RECORD(Actor, actor)

/* fortress_wp_802f11f4.c leaves the weakened opponent in +680. Another
 * fighter enters on the opposite side, runs up and strikes it. */
void fortress_run_mirror_attacker(void)
{
    Controller *opponent = (Controller *)SELF->field680;
    Actor *actor;
    u32 *selector;
    int palette, distance;

    controller_clone_alloc(0x15, fortress_run_mirrored_effects);
    if (opponent->actor->x < 0)
        fortress_mirror_x = 0x47E00;
    else
        fortress_mirror_x = -0x47E00;
    controller_remove_masked(0x51, 0xFFFF);
    trigger_window.max_x = trigger_window.min_x = fortress_mirror_x;
    view_scale = 0x200;
    view_limits_locked = 1;
    trigger_window.x_mode = 1;
    fortress_force_mirror = 1;
    controller_wait(30);

    palette = palette_acquire(field_801AE714 + 0x1A4, 0x100, 0);
    selector = (u32 *)field_801AE714;
    actor_from_selector(selector, 0, field_801AE714, 1);
    selector = (u32 *)*selector;
    SELF->stream = field_801AE714 + (u32)selector;
    actor = SELF->actor;
    OWN->texture_copy = texture_acquire(0x7E, 0x80);
    OWN->palette = palette - 128;
    OWN->render = 0x1040;
    OWN->flags = 0x12;
    OWN->kind = 0x1C;
    OWN->x = fortress_mirror_x;
    OWN->y = 0xFFFF1CA8;
    OWN->y = scene_floors[find_floor_by_span(0x30, OWN->x >> 8, -0xE4)].y << 8;
    SELF->floor_y = OWN->y;
    OWN->layer = 0;
    OWN->body_height = 108;
    actor_sample_floor_y(actor);
    actor_list_insert(actor, &active_actors);
    if (opponent->actor->x < OWN->x) {
        player_set_horizontal_velocity((byte *)actor, -0x90000);
        OWN->render |= 0x10;
    } else {
        player_set_horizontal_velocity((byte *)actor, 0x90000);
    }
    animation_select_stream(0, 0x2B);
    animation_rate_init(2);
    do {
        animation_rate_advance();
        controller_wait(1);
        distance = OWN->x - opponent->actor->x;
        if (distance < 0)
            distance = opponent->actor->x - OWN->x;
        trigger_window.min_x = trigger_window.max_x = OWN->x;
    } while (distance > 0x6E00);
    actor_clear_motion(actor);
    animation_select_stream(0, 4);
    animation_play_phase(3);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), TARGET_RECORD(Actor, SELF->actor)->kind);
    animation_select_stream(0, 11);
    animation_play_phase(4);
    sfx_play_panned(0x185, 0, sfx_pan_from_view());
    if (opponent->actor->x < OWN->x)
        opponent->actor->render &= ~0x10;
    else
        opponent->actor->render |= 0x10;
    actor_install_reaction((int)reaction_thrown_into_background, opponent);
    camera_shake_one_tick();
    controller_wait(40);
    animation_play_phase(4);
    animation_select_stream(0, 0);
    animation_play_phase(8);
}
