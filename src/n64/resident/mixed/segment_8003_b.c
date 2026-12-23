#include "action_calls.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
/* Both argument registers are zero-extended at this site. */
extern void animation_step_primary_at_word(u16, u16);
extern int action_run_strike_window(int, int, int, int, int, int);
extern void action_run_recovery(u16 action, u16 ticks);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern u16 field_8009FB8C[];
extern u16 g_stage_selector;
extern void pickup_presentation_spawn(void);
extern int stage_id;
/* Stage 4 call into the Prison bank at its local VMA. */
extern void prison_start_urn_scene(void);
extern void controller_remove_masked(u16, u16);
extern int view_height_above_floor;
extern byte *scene_floors;
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern Trigger *scene_trigger;
extern void stage_begin_scene_change(int);
extern int trigger_window_max_y;
extern void input_install_owner_action(int, int);

void animation_step_linked_primary(int arg0, int arg1)
{
    Controller *controller;

    controller = g_current_controller;
    g_current_controller = controller->opponent;
    animation_step_primary_at_word(arg0 & 0xFFFF, arg1 & 0xFFFF);
    g_current_controller = controller;
}

void animation_flip_bounds_facing(Actor *actor)
{
    u16 render = actor->render ^ ACTOR_FLIP_X;
    actor->render = render;
    animation_bind_bounds_frame(0, actor->bounds, render);
}

void animation_play_bounds_stream(int ticks)
{
    Actor *actor;

    actor = g_current_controller->actor;
retry:
    if ((animation_step_bounds_stream(actor) & 0xFFFF) != 0x8000) {
        controller_wait(ticks & 0xFFFF);
        goto retry;
    }
    g_current_controller->stream += 4;
    controller_wait(ticks & 0xFFFF);
}

void player_sweep(void)
{
    Actor *actor;

    actor = g_current_controller->actor;
    action_begin(actor);
    gameplay_sfx_wrapper(0x12, 0, (int) sfx_pan_from_view());
    sfx_play_random_kind_sound(0, 2, 0, (int) sfx_pan_from_view(), (int) g_current_controller->actor->kind);
    g_current_controller->strike_index = 0xD;
    if ((action_run_strike_window(2, (int) field_8009FB8C[actor->kind], 0x105, 0x15, 3, 0xD) & 0xFFFF) == 0x8000) {
        controller_wait(0xA);
    }
    action_run_recovery(0U, 4U);
}

/* No active dispatch slot identified. Only the signed +0A test is
 * established. The display units and the role of this cutoff are open. */
int func_8003A2E4(const short *record)
{
    return record[5] < -0x730;
}

int particle_lifetime_expired(ParticleNode *out, ParticleEmitter *spec)
{
    return spec->lifetime < (short)out->ticks;
}

void particle_step_half_rate_frame(ParticleNode *out, ParticleEmitter *unused)
{
    u16 old = out->ticks++;
    if (old & 1) out->frame++;
    out->velocity[0] += out->acceleration[0];
    out->velocity[1] += out->acceleration[1];
    out->velocity[2] += out->acceleration[2];
    out->position[0] += out->velocity[0];
    out->position[1] += out->velocity[1];
    out->position[2] += out->velocity[2];
}

void particle_step_spread_bounce(ParticleNode *out, ParticleEmitter *spec)
{
    out->velocity[0] += out->acceleration[0];
    out->velocity[1] += out->acceleration[1];
    out->velocity[2] += out->acceleration[2];
    out->ticks++;
    out->position[0] += out->velocity[0];
    out->position[1] += out->velocity[1];
    out->position[2] += out->velocity[2];
    if ((spec->spread >> 1) < (short)out->position[1]) {
        out->velocity[1] = -((u16)spec->values[1] * 8);
        out->position[1] = spec->spread >> 1;
    }
}

/* Slot 5 of the Earth, Prison and Fortress trigger tables. Each dispatcher
 * passes the trigger index in a0 even though this target ignores it. */
void trigger_dispatch_stage_progress(int unused_index)
{
    switch (stage_id) {
    case 4:
        prison_start_urn_scene();
        return;
    case 3:
        if ((short) g_stage_selector == 6) {
            g_stage_selector = 7;
            controller_clone_alloc(0x15, pickup_presentation_spawn);
        }
        return;
    }
}

void trigger_apply_prison_height_limit(int trigger_index)
{
    int max_y, origin;
    byte *player;

    if (stage_id == 4) {
        origin = view_height_above_floor;
        player = (byte *)player_actor;
        /* This subtype indexes the 0xB8-byte floor records with its first
         * payload word. trigger_window_max_y is trigger_window.max_y. */
        max_y = (*(int *)(scene_floors + scene_trigger[trigger_index].arg0 * 0xB8 + 4) << 8) - origin;
        trigger_window_max_y = max_y;
        if ((max_y < ((*(int *)(player + 0x30) - origin) - 0x6E00)) && (g_player_controller->action != 0x30F)) {
            player_set_horizontal_velocity((byte *) player, 0U);
            controller_remove_masked(0x56U, 0xFFFFU);
            controller_wait(0x1E);
            stage_begin_scene_change(0x14);
        }
    }
}

void input_run_release_stub(void) {}

void input_run_press_stub(void) {}

void input_event_6_press_stub(void) {}

void controller_transfer_to_tagged(int arg0)
{
    Controller *controller;

    controller = controller_find_masked((-(g_current_controller->actor->tag == 2) & 0x205) | 0x204, 0xFFFFU);
    if (controller == 0) {
        input_install_owner_action(0, arg0);
    }
    if (controller->field680 == g_current_controller->actor->tag) {
        controller_exit_current();
        return;
    }
    input_install_owner_action(0, arg0);
}
