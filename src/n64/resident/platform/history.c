/* The word tables and the six-halfword shift register each have two
 * storage locations selected by the current controller's actor. */
#include "player_input.h"

extern u32 field_802C0CF8[], field_801AF3B0[], field_800EEBC0[], field_802C0C20[];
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
    u32 *table = field_802C0CF8;
    if (g_current_controller->actor == player_actor) table = field_801AF3B0;
    *out = table;
    return *table;
}

u32 input_history_release_ring(u32 **out)
{
    u32 *table = field_800EEBC0;
    if (g_current_controller->actor == player_actor) table = field_802C0C20;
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
