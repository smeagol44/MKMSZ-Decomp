#include "action_calls.h"
#include "restart.h"

extern int *field_800AF340[];
extern u16 field_802ECD88;
extern u16 strike_test_contact(int a, u16 b);
extern int actor_left_view(Actor *a, int margin);
extern void func_80045048(void);
extern void func_80045104(void);
extern void func_80064C18(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void texture_release(int id);

void func_800451B0(void)
{
    Actor *actor = g_current_controller->actor;
    int hit;

    func_80064C18(0x1CD, 0, func_80064FA4());
    if (actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x60000);
    else
        player_set_horizontal_velocity((byte *)actor, 0x60000);
    animation_rate_init(2);
    do {
        hit = strike_test_contact(field_800AF340[g_current_controller->actor->field78][0x12], 0);
        if (hit == 0x8000)
            break;
        animation_rate_advance();
        controller_wait(1);
    } while (!actor_left_view(actor, 60));

    if (hit == 0x8000) {
        if (field_802ECD88 == 1) {
            RESUME_WITH_TARGET(func_80045048);
        } else {
            RESUME_WITH_TARGET(func_80045104);
        }
    }
    sfx_stop_descriptor(0x1CD);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(g_current_controller->actor->texture102);
    controller_exit_current();
}
