/* Exploratory allocation and aliasing test. Only word zero of the external
 * symbol is read. Its source type and the original update order are unknown.
 * Keep this variant out of the maintained build. */
#include "actors.h"
extern Controller *free_controllers;
extern u16 controller_count;
extern int field_802E7204[];
/* The scheduler copies the current argument words, including the Fire index.
 * It does not duplicate the entire parent controller. */
Controller *controller_clone_alloc(int type, Process entry)
{
    register Controller *child __asm__("$2") = free_controllers;
    register Controller *parent __asm__("$4");
    register Controller *next __asm__("$6");
    if (!child) return 0;
    parent = g_current_controller;
    next = child->next;
    child->next = parent->next;
    parent->next = child;
    child->field628 = 0;
    child->field630 = 0;
    child->type = type;
    child->wait_ticks = 1;
    child->saved = child->sp = (byte *)child + 0x628;
    child->entry = entry;
    child->field14 = *field_802E7204;
    child->request = 0;
    child->field6DE = 0;
    child->actor = parent->actor;
    child->stream = parent->stream;
    child->arg0 = parent->arg0;
    child->records = parent->records;
    child->args[0] = parent->args[0];
    child->args[1] = parent->args[1];
    child->args[2] = parent->args[2];
    controller_count++;
    free_controllers = next;
    child->args[3] = parent->args[3];
    child->args[4] = parent->args[4];
    child->args[5] = parent->args[5];
    child->args[6] = parent->args[6];
    child->args[7] = parent->args[7];
    return child;
}
