#include "action_calls.h"
#include "scene_trigger.h"
extern Trigger *scene_trigger;
extern short wind_dust_alpha;
extern int random_uniform(int);
extern signed char sfx_pan_at_world_x(int);

void wind_activate_trigger_37_with_sound(void)
{
    int i, r;

    for (i = 0; i < 0x80; i++) {
        wind_dust_alpha = i;
        if (i == 40)
            scene_trigger[37].active = 1;
        if (!(i & 0xF))
            gameplay_sfx_wrapper(random_uniform(2) + 0x6F, 0, 0x40);
        controller_wait(4);
    }
    for (;;) {
        if (((player_actor->x >> 8) - scene_trigger[37].x < 0 ?
             scene_trigger[37].x - (player_actor->x >> 8) :
             (player_actor->x >> 8) - scene_trigger[37].x) < 0x5DC) {
            r = random_uniform(2);
            gameplay_sfx_wrapper(r + 0x6F, 0, sfx_pan_at_world_x(scene_trigger[37].x));
        }
        controller_wait(30);
    }
}
