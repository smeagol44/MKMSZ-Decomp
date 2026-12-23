#include "actors.h"
extern u16 **strike_lists_by_kind[];

void strike_store_record_pointer(u16 index)
{
    Controller *c = g_current_controller;
    c->input = strike_lists_by_kind[c->actor->kind][index];
}
