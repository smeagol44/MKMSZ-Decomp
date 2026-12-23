#include "action_calls.h"
#include "restart.h"

extern void actor_set_velocity_from_opponent(Controller *, Actor *, int);

/* Argument 13 leaves that component alone. Both entries compute a
 * magnitude even though only 800321D0 uses it in its motion loop. */
#define SET_MOTION() { \
    if (phase != 13) actor->velocity_y = phase; \
    if (step != 13) actor->acceleration_y = step; \
    if (velocity != 13) actor_set_velocity_from_opponent(g_current_controller, actor, velocity); \
    limit = 0; \
    if (velocity != 13) { \
        limit = velocity; \
        if (velocity < 0) limit = 0u - limit; \
    } \
}

#define SET_ANIMATION() { \
    if (animation >= 0) { \
        if ((animation >> 16) == 0) \
            animation_select_stream(0, animation & 0xFFF); \
        else \
            animation_select_stream(1, (short)animation); \
    } \
    if ((short)rate != 13) animation_rate_init((u16)rate); \
    g_current_controller->field68C = (Controller *)g_current_controller->args[4]; \
    if (actor->y > g_current_controller->floor_y) \
        actor->y = g_current_controller->floor_y; \
}

#define LAND() { \
    actor->acceleration_y = 0; \
    actor_clear_motion(actor); \
    actor->y = g_current_controller->floor_y < 30000 ? g_current_controller->floor_y : actor->y; \
    g_current_controller->airborne_ticks = 0; \
}

extern u32 field_8009A8EC;
extern int field_8009A8FC;
extern byte field_8009F988[];
extern int field_802E7DFC;
extern void wind_boss_take_off(void);

void actor_run_airborne_motion(Actor *actor, int velocity, int phase, int step, int rateWord, int animation)
{
    u32 facing = field_8009A8EC;
    u16 rate = rateWord;
    register int limit __asm__("$19");
    int upper;
    Process callback;
    Actor *current;

    g_current_controller->airborne_ticks = 0;
    SET_MOTION();
    if (limit < 0x60000)
        limit = 0x60000;
    SET_ANIMATION();
    if (!limit)
        limit = 0x30000;
    /* The loop uses both signs of this bound. */
    upper = limit;
    do {
        g_current_controller->airborne_ticks++;
        controller_wait(1);
        if (actor == player_actor && field_802E7DFC != (int)field_8009F988 &&
            facing != field_8009A8EC) {
            actor->render ^= 0x10;
            facing = field_8009A8EC;
        }
        if (actor == player_actor && field_802E7DFC != (int)field_8009F988 &&
            (*g_current_controller->input & 0x8000)) {
            actor->velocity_x -= 0x8000;
            actor->saved_velocity_x -= 0x8000;
        }
        if (actor == player_actor && field_802E7DFC != (int)field_8009F988 &&
            (*g_current_controller->input & 0x2000)) {
            actor->velocity_x += 0x8000;
            actor->saved_velocity_x += 0x8000;
        }
        if ((int)actor->velocity_x > upper) {
            actor->velocity_x = upper;
            actor->saved_velocity_x = upper;
        }
        if ((int)actor->velocity_x < -upper) {
            actor->velocity_x = -upper;
            actor->saved_velocity_x = -upper;
        }
        callback = (Process)g_current_controller->field68C;
        if (callback)
            callback();
        animation_rate_advance();
        current = g_current_controller->actor;
        if (current->kind == 8 && (u32)current->y > 0xFFF5F900) {
            RESUME(wind_boss_take_off);
        }
    } while (actor->y < g_current_controller->floor_y &&
             g_current_controller->airborne_ticks && !g_current_controller->rope_attached);
    LAND();
}

void actor_run_timed_motion(Actor *actor, int velocity, int phase, int step, u16 rate, int animation)
{
    register int i __asm__("$16");
    register int limit __asm__("$21");
    Process callback;

    g_current_controller->airborne_ticks = 1;
    SET_MOTION();
    SET_ANIMATION();
    /* Keep the stock unused magnitude across the animation setup. */
    __asm__("" : : "r"(limit));
    for (i = 0; i < 90; i++) {
        controller_wait(1);
        if (field_8009A8FC) {
            if (phase != 13)
                actor->velocity_y = phase;
        } else {
            callback = (Process)g_current_controller->field68C;
            if (callback)
                callback();
        }
        animation_rate_advance();
    }
    LAND();
}
