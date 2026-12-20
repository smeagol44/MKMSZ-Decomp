#include "actors.h"
typedef struct { int w[0x45]; } ActorBody;
extern int field_800A1600;
extern void texture_release(int id);
extern void controller_wait(int ticks);
extern void controller_exit_current(void);
extern int animation_advance(byte *);
void func_80060D14(void)
{
    int ticks = field_800A1600;
    Actor *copy = (Actor *)g_current_controller->args[6];
    Bounds *b;
    int texture;
    if (*(u32 *)g_current_controller->stream) {
        do {
            animation_advance((byte *)g_current_controller->actor);
            *(ActorBody *)&copy->field4 = *(ActorBody *)&g_current_controller->actor->field4;
            b = copy->bounds;
            copy->x += b->dx << 9;
            copy->field38 += b->dx << 9;
            copy->render |= 0x10;
            copy->fieldFA = 0;
            controller_wait((u16)ticks);
        } while (*(u32 *)g_current_controller->stream);
    }
    texture = *(short *)&g_current_controller->actor->texture_copy;
    actor_list_remove(g_current_controller->actor, &active_actors);
    actor_list_remove(copy, &active_actors);
    controller_wait(2);
    texture_release(texture);
    controller_exit_current();
}
