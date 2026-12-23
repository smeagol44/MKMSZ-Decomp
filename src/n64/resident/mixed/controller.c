#include "view_vector.h"
extern Controller *free_controllers;
extern u16 controller_count;
/* Only word zero is established. Array addressing affects GCC scheduling. */
extern int field_802E7204[];
extern byte scheduler_context[];
extern void func_8007CAF8(byte *, void *);
extern Controller controller_sentinel;
extern int animation_advance(byte *);

extern Controller controller_pool[];
extern void context_save(byte *);

/* The loop writes 64 links then terminates a 65th record. The sentinel
 * is separate. This does not establish a safe live gameplay count. */
void controller_pool_init(void)
{
    int i;
    controller_count = 0;
    controller_sentinel.next = 0;
    free_controllers = controller_pool;
    for (i = 0; i < 64; i++)
        controller_pool[i].next = &controller_pool[i + 1];
    controller_pool[64].next = 0;
    g_current_controller = &controller_sentinel;
    context_save(scheduler_context);
}

/* The scheduler copies the current argument words, including the Fire index.
 * It does not duplicate the entire parent controller. GCC 2.7 needs the child
 * in the return register across both paths. */
Controller *controller_clone_alloc(int type, Process entry)
{
    register Controller *child __asm__("$2") = free_controllers;
    Controller *parent;
    Controller *next;
    if (free_controllers) {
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
        child->arg1 = parent->arg1;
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
    return 0;
}

void controller_remove(Controller *target)
{
    Controller *prev, *c;
    if (!target || target == g_current_controller) return;
    prev = &controller_sentinel;
    while (prev->next) {
        c = prev->next;
        if (target == c) {
            u16 count = controller_count;
            Controller *next = c->next;
            Controller *free = free_controllers;
            free_controllers = c;
            controller_count = count - 1;
            prev->next = next;
            c->next = free;
            return;
        }
        prev = c;
    }
}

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

/* Hand dispatch back the predecessor so its next step finds the successor.
 * Context restore does not return here. Keep the unmatched-target spin. */
void controller_exit_current(void)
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

extern short scheduler_mode;
extern u16 scheduler_extra;
extern void scheduler_count_extra_ticks(void);
extern u32 saved_entry_count;
extern Process saved_entries[];

enum {
    SCHEDULER_RESTRICTED_MODE = 3,
    SCHEDULER_RESTRICTED_CLASS = 0x400,
    SCHEDULER_CLASS_MASK = 0xFF00,
    SAVED_ENTRY_SLOTS = 16
};

/* Reload the cursor after a switch. Normal dispatch subtracts the extra
 * ticks and saturates expired waits at zero. Restricted dispatch instead
 * resumes one class only on the exact transition from one to zero. */
void controller_dispatch(void)
{
    short i;

    g_current_controller = &controller_sentinel;
    scheduler_count_extra_ticks();
    if (scheduler_mode < SCHEDULER_RESTRICTED_MODE) {
        while (g_current_controller->next) {
            g_current_controller = g_current_controller->next;
            g_current_controller->wait_ticks -= (short)(scheduler_extra + 1);
            if ((short)g_current_controller->wait_ticks <= 0) {
                g_current_controller->wait_ticks = 0;
                saved_entry_count = 0;
                for (i = 0; i < SAVED_ENTRY_SLOTS; i++)
                    saved_entries[i] = 0;
                func_8007CAF8((byte *)&g_current_controller->entry, scheduler_context);
            }
        }
    } else {
        while (g_current_controller->next) {
            g_current_controller = g_current_controller->next;
            if ((g_current_controller->type & SCHEDULER_CLASS_MASK) == SCHEDULER_RESTRICTED_CLASS &&
                --g_current_controller->wait_ticks == 0)
                func_8007CAF8((byte *)&g_current_controller->entry, scheduler_context);
        }
    }
    scheduler_extra = 0;
    g_current_controller = 0;
}

void controller_wait(int ticks)
{
    Controller *c = g_current_controller;
    c->wait_ticks = ticks;
    func_8007CAF8(scheduler_context, &c->entry);
}

/* Start the predecessor scan after the sentinel, as in the ROM. */
void controller_swap(Controller *a, Controller *b)
{
    Controller *c = &controller_sentinel;
    Controller *before_a = 0, *before_b = 0, *next;
    while (c->next) {
        c = c->next;
        if (c->next == a) before_a = c;
        if (c->next == b) before_b = c;
    }
    if ((before_a != 0) & (before_b != 0)) {
        before_a->next = b;
        before_b->next = a;
        next = a->next;
        a->next = b->next;
        b->next = next;
    }
}

extern u16 counter_80111EA2;
void scheduler_count_extra_ticks(void)
{
    counter_80111EA2 += scheduler_extra;
    if (counter_80111EA2 >= 56) counter_80111EA2 = 0;
}

extern Controller *controller_head;
extern Controller *saved_head, *saved_next;
void controller_isolate(void)
{
    Controller *c = g_current_controller;
    Controller *head = controller_head;
    Controller *next = c->next;
    saved_head = head;
    controller_sentinel.next = g_current_controller;
    saved_next = next;
    g_current_controller->next = 0;
}

void controller_rejoin(void)
{
    controller_sentinel.next = saved_head;
    saved_head = 0;
    g_current_controller->next = saved_next;
}

void actor_enable_blending(void)   { g_current_controller->actor->flags |= 0x2000; }
void actor_disable_blending(void) { g_current_controller->actor->flags &= ~0x2000; }
void actor_hide(void)     { g_current_controller->actor->flags |= 0x20; }
void actor_show(void)   { g_current_controller->actor->flags &= ~0x20; }

/* Round odd delays above one down. Phase end takes precedence even when
 * the same result also carries the normal yield bits (e.g. 0x4002). */
void animation_play_phase(u16 ticks)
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

extern int view_scale, view_divisor;
/* +0x14 is the start of the observed three-word translation. */
extern struct { byte matrix[20]; Vec offset; } view_matrix;

/* Scale the half-screen before adding the fixed margin. Only X and Y
 * are compared and equality is still inside. */
int actor_outside_padded_view(Actor *a)
{
    int xlimit = view_scale * 160 / view_divisor;
    int ylimit = view_scale * 120 / view_divisor;
    Vec input, out;
    input.x = a->x >> 8;
    input.y = a->y >> 8;
    input.z = a->z >> 8;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    xlimit += 112;
    ylimit += 112;
    if ((out.x < 0 ? -out.x : out.x) > xlimit) return 1;
    if ((out.y < 0 ? -out.y : out.y) > ylimit) return 1;
    return 0;
}
