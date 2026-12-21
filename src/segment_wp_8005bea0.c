#include "actors.h"
#include "paired_animation.h"
extern void actor_set_input_map(Actor *a, int value);
extern void actor_clear_motion(Actor *a);
extern byte field_8009F988[];
extern short field_802E83E0;
void actor_restart_linked_action(u16 mode, Process entry)
{
    Controller *c;
    if (mode == 1) field_802E83E0 = 0x40;
    actor_clear_motion(g_current_controller->field63C);
    actor_set_input_map(g_current_controller->field63C, (int)field_8009F988);
    c = g_current_controller;
    g_current_controller = c->field640;
    g_current_controller->action = 0;
    g_current_controller->field6BE |= 4;
    g_current_controller = c;
    install_action(c->field640, entry);
}
