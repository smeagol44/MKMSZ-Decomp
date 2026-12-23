#include "action_calls.h"
#include "triples.h"
#include "target_access.h"

extern short g_stage_selector;
extern byte *prison_intro_file, *pickup_resources;
extern ParticleEmitter field_802F1600, field_802F1680;
extern short D_802F1778, fortress_force_mirror;
extern int fortress_mirror_x;
extern byte input_map_empty[], input_map_standing[];
extern void run_particle_emitter(void), fortress_player_hold(void), pickup_action(void);
extern void player_set_horizontal_velocity(byte *, u32);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern signed char sfx_pan_at_fixed_x(int);

/* A failed request leaves +6E0 zero. Both calls still read and write
 * the render halfword, then read X before restoring the resource base. */
#define EFFECT(at) { \
    saved = pickup_resources; \
    pickup_resources = resource; \
    g_current_controller->actor = 0; \
    effect_create_actor(2, palette, (at), -0xF358, 0, 0); \
    TARGET_AT(u16, g_current_controller->actor, 0x8C) &= ~0x1000; \
    sound_x = TARGET_AT(int, g_current_controller->actor, 0x2C); \
    pickup_resources = saved; \
    gameplay_sfx_wrapper(0x1E9, 0, sfx_pan_at_fixed_x(sound_x)); \
}

void fortress_run_mirrored_effects(void)
{
    byte *resource, *palette;
    int x, sound_x;
    byte *saved;

    /* The palette for selector 8 belongs to file 93. Late setup's
     * selector 9 uses file 6A via the ordinary pickup resource slot. */
    if (g_stage_selector == 8) {
        resource = prison_intro_file;
        palette = resource + 0x4ED18;
    } else {
        resource = pickup_resources;
        palette = resource + 0x15784;
    }

    D_802F1778 = 0;
    field_802F1600.countdown = 0x7FF0FFFF;
    field_802F1600.threshold = 6;
    g_current_controller->arg0 = (int)&field_802F1600;
    controller_clone_alloc(0x15, run_particle_emitter);
    field_802F1680.countdown = 0x7FF0FFFF;
    field_802F1680.threshold = 6;
    g_current_controller->arg0 = (int)&field_802F1680;
    controller_clone_alloc(0x15, run_particle_emitter);

    while (!D_802F1778) {
        u16 action;
        controller_wait(2);
        action = g_player_controller->action;
        if (action == 0x302 || action == 0x303 ||
            ((action == 0x305) | (action == 0x307)) || action == 0x30E ||
            fortress_force_mirror == 1) {
            /* The forced sequence keeps the player in place.
             * Otherwise the two strict windows each have radius 0x2100. */
            if (fortress_force_mirror == 1)
                x = fortress_mirror_x;
            else if ((u32)player_actor->x - 0x45D01 < 0x41FF)
                x = 0x47E00;
            else if ((u32)player_actor->x + 0x49EFF < 0x41FF)
                x = -0x47E00;
            else
                continue;

            player_actor->flags |= 0x100;
            actor_set_input_map(player_actor, (int)input_map_empty);
            special_lock = 1;
            install_action(g_player_controller, fortress_player_hold);
            player_set_horizontal_velocity((byte *)player_actor, 0);
            if (!fortress_force_mirror)
                player_actor->x = x;
            EFFECT(x);
            controller_wait(20);
            player_actor->flags |= 0x20;
            controller_wait(20);
            if (!fortress_force_mirror)
                player_actor->x = -x;
            EFFECT(-x);
            controller_wait(20);
            player_actor->flags &= ~0x20;
            controller_wait(20);
            player_actor->flags &= ~0x100;
            actor_set_input_map(player_actor, (int)input_map_standing);
            special_lock = 0;
            g_player_controller->request = 0;
            install_action(g_player_controller, pickup_action);

            /* These words gate births. Neither emitter is stopped. */
            field_802F1600.threshold = 0;
            field_802F1680.threshold = 0;
            fortress_force_mirror = 0;
            controller_wait(240);
            if (D_802F1778)
                break;
            field_802F1600.threshold = 6;
            field_802F1680.threshold = 6;
        }
    }
    controller_exit_current();
}
