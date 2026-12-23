/* Water God: uppercut entrance and defeat. */
#include "action_calls.h"
#include "paired_animation.h"
#include "action_view.h"
#include "actors.h"

extern void player_move_uppercut(void);
extern void player_show_paired_overlay_effects(void);
extern void actor_flip_facing(byte *actor);
extern int strike_query(int, int);
extern void animation_step_primary_at_word(u16 words, short index);
extern void animation_step_secondary_at_word(u16 words, short index);
extern int actor_faces_player(void);
extern void enemy_launch_ground_strike(void);
extern void controller_remove_masked(u16, u16);
extern byte music_track_params[];
extern signed char field_802C187B;
extern int random_uniform(int);
extern void wait_for_pickup_handoff(void);
extern void track_actor_x_window(void);
extern void water_god_defeat_splash(void);
extern void effect_play_at_copied_position(void);
extern void effect_drop_debris(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void wess_stop_tag(int);
extern int texture_acquire(short, short);
#define SFX(id) gameplay_sfx_wrapper(id, 0, sfx_pan_from_view())
/* Spawns a effect_play_at_copied_position child at the actor offset (dx, dy) with a w x h
 * texture; args[4] is saved around the spawn. */
#define SPAWN_TEXTURED(w, h, dx, dy)                                                        \
    tex = texture_acquire(w, h);                                                            \
    if (tex > 0) {                                                                          \
        saved = g_current_controller->args[4];                                              \
        g_current_controller->arg0 = g_current_controller->actor->x + (dx);                 \
        g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y + (dy)); \
        g_current_controller->args[0] = g_current_controller->actor->z;                     \
        g_current_controller->args[1] = 0;                                                  \
        g_current_controller->args[2] = 5;                                                  \
        g_current_controller->args[3] = 1;                                                  \
        g_current_controller->args[4] = tex;                                                \
        controller_clone_alloc(0x100, effect_play_at_copied_position);                                       \
        g_current_controller->args[4] = saved;                                              \
        sfx_play_random_sound(0xF8, 2, 0, sfx_pan_from_view());                                         \
    }
/* Animation frames played forward, calling water_god_defeat_splash every other frame. */
#define FORWARD(n, ticks)                                                                   \
    for (i = 0; i < n; i++) {                                                               \
        animation_advance((byte *)g_current_controller->actor);                             \
        controller_wait(ticks);                                                             \
        if (i & 1) water_god_defeat_splash();                                                         \
    }
/* Same, stepping the stream back two words around each frame. */
#define BACKWARD(n, ticks)                                                                  \
    for (i = 0; i < n; i++) {                                                               \
        g_current_controller->stream -= 4;                                                  \
        animation_advance((byte *)g_current_controller->actor);                             \
        g_current_controller->stream -= 4;                                                  \
        controller_wait(ticks);                                                             \
        if (i & 1) water_god_defeat_splash();                                                         \
    }
/* Forward frames with a textured spawn on frame 3. */
#define FORWARD_SPAWN(n, w, h, dx, dy)                                                      \
    i = 0;                                                                                  \
    do {                                                                                    \
        animation_advance((byte *)g_current_controller->actor);                             \
        controller_wait(6);                                                                 \
        if (i & 1) water_god_defeat_splash();                                                         \
        if (i == 3) {                                                                       \
            SPAWN_TEXTURED(w, h, dx, dy);                                                   \
        }                                                                                   \
        i++;                                                                                \
    } while (i < n)
#define SPAWN_DEBRIS(dy)                                                                    \
    for (i = 0; i < 0xF;) {                                                                 \
        g_current_controller->arg0 = g_current_controller->actor->x;                        \
        g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y + (dy)); \
        i++;                                                                                \
        g_current_controller->args[0] = g_current_controller->actor->z;                     \
        g_current_controller->args[1] = (random_uniform(0x2000) - 0x1000) << 8;              \
        g_current_controller->args[2] = (random_uniform(0x1000) - 0x800) << 8;               \
        controller_clone_alloc(0x100, effect_drop_debris);                                       \
    }
extern Controller *controller_clone_alloc(int, Process);
extern signed char sfx_pan_from_view(void);

void water_god_appear_under_player(void)
{
    int temp_v1;

    g_current_controller->actor->x = g_player_controller->actor->x;
    player_show_paired_overlay_effects();
    gameplay_sfx_wrapper(0xF7, 0, (int) sfx_pan_from_view());
    animation_select_stream(1U, 1);
    animation_play_phase(2U);
    strike_query(strike_lists_by_kind[g_current_controller->actor->kind]->strike19, 0);
    animation_step_secondary_at_word(6U, 1);
    g_current_controller->args[4] = 0;
    actor_run_airborne_motion(g_current_controller->actor, 0, -0x70000, 0x7851, 4, -1);
    temp_v1 = difficulty + g_current_controller->difficulty_bias;
    if ((temp_v1 >= 4) && ((temp_v1 >= 7) || (random_permille(0x1F4) != 0x4000)) && (random_permille(0x2BC) != 0x4000)) {
        if ((actor_faces_player() & 0xFFFF) == 0x4000) {
            actor_flip_facing((byte *) g_current_controller->actor);
        }
        animation_step_primary_at_word(2U, 0);
        controller_wait(4);
        enemy_launch_ground_strike();
    }
}

void water_god_defeat_splash(void)
{
    u32 saved;
    int i;
    int tex = texture_acquire(0x24, 0x20);
    if (tex > 0) {
        saved = g_current_controller->args[4];
        g_current_controller->arg0 = g_current_controller->actor->x + ((random_uniform(0x1E) - 0xF) << 8);
        g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y - (random_uniform(0x60) << 8) - 0x4600);
        g_current_controller->args[0] = g_current_controller->actor->z;
        g_current_controller->args[1] = 0;
        g_current_controller->args[2] = 4;
        g_current_controller->args[3] = 1;
        g_current_controller->args[4] = tex;
        controller_clone_alloc(0x100, effect_play_at_copied_position);
        g_current_controller->args[4] = saved;
        sfx_play_random_sound(0xF8, 2, 0, sfx_pan_from_view());
    }
    for (i = 0; i < 4;) {
        g_current_controller->arg0 = g_current_controller->actor->x + ((random_uniform(0x1E) - 0xF) << 8);
        g_current_controller->arg1 = (struct Pickup *)(g_current_controller->actor->y - (random_uniform(0x60) << 8) - 0x5A00);
        i++;
        g_current_controller->args[0] = g_current_controller->actor->z;
        g_current_controller->args[1] = (random_uniform(0x1000) - 0x800) << 8;
        g_current_controller->args[2] = (random_uniform(0x800) - 0x400) << 8;
        controller_clone_alloc(0x100, effect_drop_debris);
    }
}

/* Global 8003xxxx processes reconstructed by Task 8B W2. Field roles are
 * observations; callee names are analysis labels. */
void water_god_defeat_sequence(void)
{
    Actor *actor;
    u32 saved;
    int i, tex, frame, dx, dy;
    controller_clone_alloc(0x15, wait_for_pickup_handoff);
    wess_stop_tag(1);
    controller_remove_masked(0x51, 0xFFFF);
    g_current_controller->arg0 = 0x3E8;
    g_current_controller->args[0] = 0xFFFE0000;
    g_current_controller->args[1] = 0x20000;
    g_current_controller->arg1 = (struct Pickup *)g_current_controller->actor;
    controller_clone_alloc(0x15, track_actor_x_window);
    *(int *)music_track_params = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x229, 1, (int)music_track_params);
    frame = 0;
    if (g_current_controller->actor->flags & 0x20) {
        g_current_controller->actor->flags &= ~0x20;
        actor_face_opponent(g_current_controller->actor);
        actor = g_current_controller->actor;
        dx = 0xFA00;
        if (actor->render & 0x10)
            actor->x = g_player_controller->actor->x + dx;
        else
            actor->x = g_player_controller->actor->x - dx;
        animation_select_stream(1, 0xD);
        SFX(0xF7);
        animation_play_phase(2);
    }
    SFX(0x100);
    animation_select_stream(0, 0x32);
    FORWARD(6, 8);
    SFX(0x100);
    BACKWARD(5, 8);
    FORWARD(6, 8);
    SFX(0x101);
    BACKWARD(5, 8);
    FORWARD_SPAWN(6, 0x60, 0x60, 0xF00, -0x6000);
    SFX(0x101);
    BACKWARD(4, 6);
    FORWARD_SPAWN(4, 0x60, 0x60, -0x800, -0x9000);
    SFX(0x100);
    BACKWARD(3, 6);
    FORWARD_SPAWN(3, 0x44, 0x40, -0x1400, -0x7000);
    SFX(0x101);
    BACKWARD(2, 6);
    FORWARD_SPAWN(2, 0x44, 0x40, 0x300, -0xA000);
    SFX(0x100);
    BACKWARD(1, 6);
    SFX(0x100);
    while (*(int *)g_current_controller->stream != 0) {
        if (frame == 0) {
            SFX(0xFD);
            SFX(0x101);
            SFX(0xF1);
            for (i = 0, dy = 0x3000; i < 3; i++, dy += 0x3000) {
                SPAWN_TEXTURED(0x44, 0x40, (random_uniform(0x1E) - 0xF) << 8, -dy);
            }
            SPAWN_DEBRIS(-0x3C00);
            SPAWN_DEBRIS(-0xBE00);
        }
        frame++;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
    }
    controller_wait(0xA);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}

void water_god_appear_with_uppercut(void)
{
    Actor *temp_v1;
    int var_v0;

    actor_face_opponent(g_current_controller->actor);
    temp_v1 = g_current_controller->actor;
    if (temp_v1->render & 0x10)
{
        var_v0 = g_player_controller->actor->x + 0x64;
    } else {
        var_v0 = g_player_controller->actor->x - 0x64;
    }
    temp_v1->x = var_v0;
    player_show_paired_overlay_effects();
    gameplay_sfx_wrapper(0xF7, 0, (int) sfx_pan_from_view());
    player_move_uppercut();
    enemy_end_action();
}
