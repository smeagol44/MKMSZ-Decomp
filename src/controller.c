#include "actors.h"
extern Controller *free_controllers;
extern u16 controller_count;
extern int field_802E7204;
extern byte scheduler_context[];
extern void func_8007CAF8(byte *, void *);
extern int animation_advance(byte *);

/* The scheduler copies the current argument words, including the Fire index.
 * It does not duplicate the entire parent controller. */
Controller *controller_clone_alloc(int type, Process entry)
{
    Controller *child = free_controllers;
    Controller *parent, *next;
    if (!child) return 0;
    parent = g_current_controller;
    next = child->next;
    child->next = parent->next;
    parent->next = child;
    child->field628 = 0;
    child->field630 = 0;
    child->type = type;
    child->field6DA = 1;
    child->saved = child->sp = (byte *)child + 0x628;
    child->entry = entry;
    child->request = 0;
    child->field6DE = 0;
    child->field14 = field_802E7204;
    child->actor = parent->actor;
    child->stream = parent->stream;
    child->arg0 = parent->arg0;
    child->records = parent->records;
    child->args[0] = parent->args[0];
    child->args[1] = parent->args[1];
    child->args[2] = parent->args[2];
    child->args[3] = parent->args[3];
    child->args[4] = parent->args[4];
    child->args[5] = parent->args[5];
    child->args[6] = parent->args[6];
    child->args[7] = parent->args[7];
    controller_count++;
    free_controllers = next;
    return child;
}

void controller_wait(int ticks)
{
    Controller *c = g_current_controller;
    c->field6DA = ticks;
    func_8007CAF8(scheduler_context, &c->entry);
}

void func_80031070(u16 ticks)
{
    Actor *actor = g_current_controller->actor;
    int result;
    if ((ticks & 1) && ticks > 1) ticks--;
    for (;;) {
        result = animation_advance((byte *)actor);
        if ((result & 3) == 2) return;
        if ((result & 0xC000) == 0x4000) controller_wait((u16)ticks);
    }
}

typedef struct { int x, y, z, pad; } Vec;
extern int view_scale, view_divisor;
extern byte view_matrix[];
extern Vec view_offset;
extern void func_80024754(byte *, Vec *, Vec *);

int func_80035260(Actor *a)
{
    int xlimit = view_scale * 160 / view_divisor;
    int ylimit = view_scale * 120 / view_divisor;
    Vec input, out;
    input.x = a->x >> 8;
    input.y = a->y >> 8;
    input.z = a->z >> 8;
    input.y += view_offset.y;
    input.z += view_offset.z;
    input.x += view_offset.x;
    func_80024754(view_matrix, &input, &out);
    if ((out.x < 0 ? -out.x : out.x) > xlimit + 112) return 1;
    if ((out.y < 0 ? -out.y : out.y) > ylimit + 112) return 1;
    return 0;
}

extern Controller controller_sentinel;
extern void func_8007CA9C(byte *);

void controller_remove_masked(u16 type, u16 mask)
{
    Controller *current = &controller_sentinel;
    Controller *prev;
    type &= mask;
    while (current->next) {
        prev = current;
        current = current->next;
        if (type == (current->type & mask) && current != g_current_controller) {
            u16 count = controller_count;
            Controller *next = current->next;
            Controller *free = free_controllers;
            free_controllers = current;
            count--;
            prev->next = next;
            current->next = free;
            current = prev;
            controller_count = count;
        }
    }
}

Controller *controller_find_masked(u16 type, u16 mask)
{
    Controller *current = &controller_sentinel;
    type &= mask;
    while (current->next) {
        current = current->next;
        if (type == (current->type & mask) && current != g_current_controller)
            return current;
    }
    return 0;
}

void func_80028564(void)
{
    Controller *target = g_current_controller;
    Controller *current = &controller_sentinel;
    Controller *prev;
    while (current->next) {
        prev = current;
        current = current->next;
        if (current == target) {
            u16 count = controller_count;
            Controller *next = current->next;
            Controller *free = free_controllers;
            free_controllers = current;
            g_current_controller = prev;
            prev->next = next;
            current->next = free;
            controller_count = count - 1;
            func_8007CA9C(scheduler_context);
        }
    }
    for (;;) {}
}
