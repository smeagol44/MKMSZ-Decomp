#include "actors.h"
extern void func_80024650(Actor *, Actor **);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void opponent_enter_mirrored(void);
extern void fighter_set_checkpoint_position(Actor *);
extern void *fill_bytes_signed_count(void *dest, int value, int count);
extern void fighter_start_dispatch(void);
extern u16 field_800BF2EC[];
extern Actor *actor_802E83DC;
extern Controller *field_802ECD90;

void opponent_create_second_fighter(void)
{
    Controller *clone;
    int y;
    u16 saved = g_current_controller->type;
    g_current_controller->type = 2;
    opponent_enter_mirrored();
    g_current_controller->type = saved;
    clone = controller_clone_alloc(2, fighter_start_dispatch);
    y = *(short *)&actor_802E83DC->y;
    field_802ECD90 = clone;
    clone->actor = actor_802E83DC;
    clone->floor_y = y;
    fill_bytes_signed_count(&clone->input, 0, 0xA0);
    field_802ECD90->health = 0xA6;
    field_802ECD90->floor_y = 0;
    field_802ECD90->input = field_800BF2EC;
    func_80024650(actor_802E83DC, &active_actors);
    fighter_set_checkpoint_position(actor_802E83DC);
    actor_802E83DC->kind = 0xFFFF;
}
