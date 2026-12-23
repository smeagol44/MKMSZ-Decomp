#include "action_calls.h"
#include "trigger_switch.h"

extern int actor_bottom_fixed(Actor *);
extern int actor_top_fixed(Actor *);
extern int field_802F2E8C;
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern int trigger_contains_actor(Actor *, int *);
extern int trigger_contains_y(int, Trigger *);
extern void sfx_play_panned(int slot, int arg, int value);
extern Trigger *scene_trigger;
extern int scene_trigger_count;
extern void effect_water_splash(void);

/* Clones inherit these words. Slots 0 and 1 arrive as actor and controller
 * pointers, then double as fixed-point x and y for the child process. */
typedef struct {
    byte pad[0x6F4];
    int word[10];
} ControllerArgs;

#define ARG(i) (((ControllerArgs *)g_current_controller)->word[i])

#define SPLASH(x, y, count, index) (                 \
    ARG(0) = (x),                                    \
    ARG(1) = (y),                                    \
    ARG(2) = 0,                                      \
    ARG(3) = (count),                                \
    ARG(4) = 0x20,                                   \
    ARG(6) = (index),                                \
    controller_clone_alloc(0x15, effect_water_splash)      \
)

/* Retain the last vertical position and remaining parameters. */
#define REPEAT_SPLASH(x, count) (                    \
    ARG(0) = (x),                                    \
    ARG(3) = (count),                                \
    ARG(6) = 0x15,                                   \
    controller_clone_alloc(0x15, effect_water_splash)      \
)

void water_watch_actor_splashes(void)
{
    Actor *actor = (Actor *)ARG(0);
    Controller *controller = (Controller *)ARG(1);
    int surface, i, ticks, x, dx, dy;

    for (;;) {
        surface = field_802F2E8C;
        /* Recheck the live slot even after its reuse by SPLASH. */
        if (!ARG(0)) {
            controller = controller_find_masked(2, 0xFFFF);
            if (!controller) {
                controller_wait(4);
                continue;
            }
            actor = controller->actor;
            actor->render &= ~0x800;
            for (i = 0; i < scene_trigger_count; i++) {
                if ((scene_trigger[i].flags & 0xFFF0) == 0x8050
                        && trigger_contains_actor(actor, (int *)&scene_trigger[i])
                        && scene_trigger[i].active
                        && trigger_contains_y((u32)actor_bottom_fixed(actor) - 0x12600, &scene_trigger[i])) {
                    surface = (u32)scene_trigger[i].y - scene_trigger[i].height;
                    actor->render |= 0x800;
                    actor->draw_priority = 10;
                    break;
                }
            }
        }

        ticks = -1;
        if (actor->render & 0x800) {
            actor->velocity_y = (int)actor->velocity_y >> 2;
            while (actor->render & 0x800) {
                if (ticks >= 11 && actor->velocity_x) {
                    ticks = 0;
                    if ((int)((u32)surface << 8) >= (int)((u32)actor_top_fixed(actor) - 0x10800)) {
                        x = actor->x;
                        x = (u32)x + (((int)actor->velocity_x >> 7) + ((int)actor->velocity_x >> 8));
                        if (actor->render & 0x10)
                            x = (u32)x - 0x1200;
                        else
                            x = (u32)x + 0x1200;
                        if (controller->action == 0x30E) {
                            SPLASH(x, ((u32)surface << 8), 8, 0x14);
                            sfx_play_panned(0xDD, 0, 0x3F);
                            ARG(0) = (u32)x + 0x2000;
                            ARG(1) = (((u32)surface - 20) << 8);
                            ARG(3) = 6;
                            ARG(6) = 0x15;
                            controller_clone_alloc(0x15, effect_water_splash);
                            sfx_play_panned(0xDE, 0, 0x3F);
                            REPEAT_SPLASH((u32)x - 0x2000, 6);
                        } else {
                            SPLASH(x, ((u32)surface << 8), 9, 0x15);
                            sfx_play_panned(0xDF, 0, 0x3F);
                            controller_wait(2);
                            ARG(0) = (u32)x + 0x1800;
                            ARG(1) = (((u32)surface - 10) << 8);
                            ARG(3) = 9;
                            ARG(6) = 0x15;
                            controller_clone_alloc(0x15, effect_water_splash);
                            controller_wait(2);
                            REPEAT_SPLASH((u32)x - 0x1800, 9);
                        }
                    }
                } else if (ticks == -1
                        && (int)((u32)surface << 8) >= (int)((u32)actor_top_fixed(actor) - 0x10800)) {
                    x = actor->x;
                    x = (u32)x + (((int)actor->velocity_x >> 7) + ((int)actor->velocity_x >> 8));
                    sfx_play_panned(0xDD, 0, 0x3F);
                    dx = dy = 0;
                    for (i = 0; i < 4; i++) {
                        SPLASH((u32)x + dx, (((u32)surface << 8) + dy), 6, 0x14);
                        /* Both draws still occur after the fourth clone. */
                        dy = -(((u32)random_uniform(30) + 16) << 8);
                        dx = (u32)random_spread(70) << 8;
                    }
                }
                controller_wait(2);
                ticks = (u32)ticks + 1;
            }
        }
        controller_wait(2);
    }
}
