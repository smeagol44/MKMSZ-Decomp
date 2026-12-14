#include "actors.h"

extern int field_802E7DFC, field_80291C08;
extern void player_set_horizontal_velocity(Actor *, u32);
extern void func_80030378(int), func_80031070(u16);
extern signed char func_80064FA4(void);
extern void func_80064B00(int, int, signed char, u16);
extern void gameplay_sfx_wrapper(int, int, int);
extern void actor_render_descriptor_bind(Actor *, u32 *);
extern void controller_wait(int);

void func_8002B05C(Actor *a, int value)
{
    if (a == player_actor) field_802E7DFC = value;
    else field_80291C08 = value;
}

void actor_clear_motion(Actor *a)
{
    a->phase = 0;
    a->field14 = 0;
    a->step = 0;
    player_set_horizontal_velocity(a, 0);
}

void func_800315FC(Actor *a, u16 delay)
{
    Controller *c;
    g_current_controller->args[6] = (u32)g_current_controller->stream;
    while (*(u32 *)g_current_controller->stream) g_current_controller->stream += 4;
    do {
        c = g_current_controller;
        c->stream -= 4;
        actor_render_descriptor_bind(a, (u32 *)(c->actor->base + *(u32 *)c->stream));
        controller_wait(delay);
    } while ((u32)g_current_controller->stream != g_current_controller->args[6]);
}

void func_800546E8(void)
{
    u16 id = g_current_controller->actor->field78;
    if ((id != 11) & (id != 29)) {
        gameplay_sfx_wrapper(16, 0, func_80064FA4());
        func_80064B00(10, 0, func_80064FA4(), g_current_controller->actor->field78);
    }
}

void func_8005480C(u16 delay, u16 repeats)
{
    func_80030378(30);
    g_current_controller->args[7] = (u32)g_current_controller->stream;
    do {
        g_current_controller->stream = (byte *)g_current_controller->args[7];
        func_80031070(delay);
    } while (--repeats);
}

typedef struct {
    byte pad[8];
    u16 position[4], velocity[4], acceleration[4], ticks;
} MotionView;

void func_8003A300(MotionView *v)
{
    v->velocity[0] += v->acceleration[0];
    v->velocity[1] += v->acceleration[1];
    v->velocity[2] += v->acceleration[2];
    v->ticks++;
    v->position[0] += v->velocity[0];
    v->position[1] += v->velocity[1];
    v->position[2] += v->velocity[2];
}
