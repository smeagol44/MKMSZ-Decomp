#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void actor_set_input_map(Actor *a, int value);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern byte field_8009F988[];
extern short field_8009FBE8;
extern short field_800BF308;
extern int field_800EEC1C;
extern int D_80111E1C;
extern int field_80111E20;
extern int field_80111E24;
extern int field_80111E48;
extern void prison_run_urn_sequence(void);

void prison_start_urn_scene(void)
{
    if (!(player_actor->render & 0x10) && player_actor->x > 0xA113FF && g_player_controller->action == 0x200) {
        int *p;
        player_set_horizontal_velocity((byte *)player_actor, 0);
        player_actor->velocity_y = 0;
        controller_clone_alloc(0x15, prison_run_urn_sequence);
        field_8009FBE8 = 1;
        field_80111E24 = 1;
        field_800EEC1C = 1;
        p = &field_80111E48;
        *p = field_80111E20 = D_80111E1C = *p;
        actor_set_input_map(player_actor, (int)field_8009F988);
        field_800BF308 = 1;
    }
}
