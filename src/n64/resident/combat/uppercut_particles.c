#include "triples.h"
#include "action_calls.h"
#include "target_access.h"

extern int D_8009FBEC;
extern byte field_800B1808[];
extern short scripted_uppercut_state;
extern int front_layer;
extern void run_particle_emitter(void), launch_uppercut_bursts(void);
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void wess_stop_tag(int);
extern int palette_acquire(byte *, short, short);
extern void palette_upload(byte *, int, short, short);
extern byte *pickup_resources;
extern int stage_id;
extern byte D_800B16C0[], *player_package;
extern Controller *volatile uppercut_prop_actor;
extern void palette_release(short);
extern int texture_acquire(short, short);
extern void texture_release(int);
/* Resident calls go to Temple and Fortress respectively on the stock routes. */
extern void overlay_target_802ECEEC(void), overlay_target_802EFD98(void);

extern ParticleEmitter field_800A1458;

#define MADE TARGET_RECORD(Actor, actor)
#define OWN TARGET_RECORD(Actor, g_current_controller->actor)

/* A still actor at the launcher's position. It stays until the controller
 * at 802C18F4 is gone. The package actor is not checked. See
 * docs/campaigns/omega/15/omega15-shared.md. */
void effect_hold_still_actor(void)
{
    Actor *actor;
    byte *base;
    int palette, texture;
    u32 *selector;

    palette = palette_acquire(D_800B16C0, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x65, 0x16);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = player_package;
    selector = (u32 *)(base + 0xFC4);
    actor = actor_from_selector(selector, 0, base, 1);
    selector = (u32 *)*selector;
    g_current_controller->stream = player_package + (u32)selector;
    MADE->texture_copy = texture;
    MADE->palette = palette - 128;
    MADE->x = g_current_controller->arg0;
    MADE->y = (int)g_current_controller->arg1;
    MADE->layer = g_current_controller->args[0];
    MADE->body_height = 0x6C;
    MADE->render = 0x1040;
    MADE->flags = 2;
    actor_list_insert(actor, &active_actors);
    animation_play_phase(8);
    while (uppercut_prop_actor)
        controller_wait(2);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)OWN->texture_copy);
    palette_release(OWN->palette + 128);
    controller_exit_current();
}

void boss_scripted_uppercut_defeat(void)
{
    Actor *actor = g_current_controller->actor;
    int x;

    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    scripted_uppercut_state = 1;
    wess_stop_tag(3);
    if (stage_id == 0) {
        actor->palette = palette_acquire(pickup_resources + 0x753C, 0x100, 0) - 0x80;
        g_current_controller->stream = pickup_resources + ((int *)pickup_resources)[7];
        actor->base = pickup_resources;
    } else {
        animation_select_stream(1, 7);
    }
    animation_advance((byte *)actor);
    controller_clone_alloc(0x15, launch_uppercut_bursts);
    D_8009FBEC = 0;
    if (stage_id == 0) {
        x = actor->x >> 8;
        field_800A1458.x = actor->render & 0x10 ? x - 69 : x + 50;
        field_800A1458.y = (actor->y >> 8) - 131;
    } else {
        x = actor->x >> 8;
        field_800A1458.x = actor->render & 0x10 ? x - 75 : x + 58;
        field_800A1458.y = (actor->y >> 8) - 122;
    }
    field_800A1458.z = 0;
    field_800A1458.bounce_y = actor->y >> 8;
    field_800A1458.threshold = 10;
    field_800A1458.countdown = 0x7FF0FFFF;
    g_current_controller->arg0 = (int)&field_800A1458;
    controller_clone_alloc(0x15, run_particle_emitter);
    controller_wait(2);
    sfx_play_panned(0x46, 3, sfx_pan_at_fixed_x(actor->x));
    controller_wait(300);
    field_800A1458.threshold = 0;
    wess_stop_tag(3);
    if (stage_id == 0) {
        sfx_play_panned(0x40, 0, 0x3F);
        overlay_target_802ECEEC();
    } else {
        overlay_target_802EFD98();
    }
    actor->layer = front_layer - 1;
    animation_play_phase(6);
    sfx_play_panned(0x10, 0, sfx_pan_from_view());
    if (stage_id == 0)
        scripted_uppercut_state = 0;
    g_current_controller->arg0 = actor->x + (actor->render & 0x10 ? -0xD6C0u : 0xD6C0u);
    g_current_controller->arg1 = (struct Pickup *)actor->y;
    g_current_controller->args[0] = actor->layer + 2;
    controller_clone_alloc(0x15, effect_hold_still_actor);
    controller_wait(300);
    field_800A1458.countdown = 0;
    controller_wait(20);
    if (stage_id != 0)
        scripted_uppercut_state = 0;
    for (;;)
        controller_wait(10000);
}
