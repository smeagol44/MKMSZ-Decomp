#include "action_calls.h"
extern int *scene_trigger;
extern short field_8009F71C;
extern int func_80015F80(int);
extern signed char func_800650EC(int);

void func_802F2920(void)
{
    int i, r;

    for (i = 0; i < 0x80; i++) {
        field_8009F71C = i;
        if (i == 40)
            scene_trigger[0x8C0 / 4] = 1;
        if (!(i & 0xF))
            gameplay_sfx_wrapper(func_80015F80(2) + 0x6F, 0, 0x40);
        controller_wait(4);
    }
    for (;;) {
        if (((player_actor->x >> 8) - scene_trigger[0x8AC / 4] < 0 ?
             scene_trigger[0x8AC / 4] - (player_actor->x >> 8) :
             (player_actor->x >> 8) - scene_trigger[0x8AC / 4]) < 0x5DC) {
            r = func_80015F80(2);
            gameplay_sfx_wrapper(r + 0x6F, 0, func_800650EC(scene_trigger[0x8AC / 4]));
        }
        controller_wait(30);
    }
}
