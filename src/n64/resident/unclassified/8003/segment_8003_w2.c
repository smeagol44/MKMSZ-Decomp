/* Global 8003xxxx processes reconstructed by Task 8B W2. Field roles are
 * observations; callee names are analysis labels. */
#include "action_calls.h"
extern void controller_remove_masked(u16, u16);
extern byte music_track_params[];
extern signed char field_802C187B;
extern int random_uniform(int);
extern void wait_for_pickup_handoff(void), track_actor_x_window(void), water_god_defeat_splash(void);
extern void effect_play_at_copied_position(void), effect_drop_debris(void);
extern void sfx_play_random_sound(int, int, int, signed char);
extern void wess_play_tagged_event_with_params(int, int, int), wess_stop_tag(int);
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
