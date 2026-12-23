/* The word tables and the six-halfword shift register each have two
 * storage locations selected by the current controller's actor. */
#include "player_input.h"

extern u32 second_press_ring[], player_press_ring[], second_direction_ring[], player_direction_ring[];
extern u16 field_802C198A[], field_80111C60[];
u32 input_history_press_ring(u32 **);
u32 input_history_step_back(u32 *, u32 *);

int input_history_peek_previous(void)
{
    u32 *table;
    u32 index = input_history_press_ring(&table);
    return (int)input_history_step_back(&index, table);
}

u32 input_history_step_back(u32 *index, u32 *table)
{
    if (!--*index) *index = 22;
    return table[*index];
}

u32 input_history_press_ring(u32 **out)
{
    u32 *table = second_press_ring;
    if (g_current_controller->actor == player_actor) table = player_press_ring;
    *out = table;
    return *table;
}

u32 input_history_release_ring(u32 **out)
{
    u32 *table = second_direction_ring;
    if (g_current_controller->actor == player_actor) table = player_direction_ring;
    *out = table;
    return *table;
}

void history_push_attack(void)
{
    Controller *c = g_current_controller;
    u16 *values = field_802C198A;
    if (c->actor == player_actor) values = field_80111C60;
    values[5] = values[4];
    values[4] = values[3];
    values[3] = values[2];
    values[2] = values[1];
    values[1] = values[0];
    values[0] = c->incoming_action;
}
