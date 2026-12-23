#include "actors.h"
extern u16 **field_800AF340[];

void strike_store_record_pointer(u16 index)
{
    Controller *c = g_current_controller;
    c->input = field_800AF340[c->actor->kind][index];
}
