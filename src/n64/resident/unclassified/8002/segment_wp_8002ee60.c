#include "actors.h"
extern void actor_list_insert(Actor *, Actor **);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void opponent_enter_mirrored(void);
extern void fighter_set_checkpoint_position(Actor *);
extern void *fill_bytes_signed_count(void *dest, int value, int count);
extern void fighter_start_dispatch(void);
extern u16 second_pad_buttons[];
extern Actor *second_fighter_actor;
extern Controller *second_fighter;

void opponent_create_second_fighter(void)
{
    Controller *clone;
    int y;
    u16 saved = g_current_controller->type;
    g_current_controller->type = 2;
    opponent_enter_mirrored();
    g_current_controller->type = saved;
    clone = controller_clone_alloc(2, fighter_start_dispatch);
    y = *(short *)&second_fighter_actor->y;
    second_fighter = clone;
    clone->actor = second_fighter_actor;
    clone->floor_y = y;
    fill_bytes_signed_count(&clone->input, 0, 0xA0);
    second_fighter->health = 0xA6;
    second_fighter->floor_y = 0;
    second_fighter->input = second_pad_buttons;
    actor_list_insert(second_fighter_actor, &active_actors);
    fighter_set_checkpoint_position(second_fighter_actor);
    second_fighter_actor->kind = 0xFFFF;
}
