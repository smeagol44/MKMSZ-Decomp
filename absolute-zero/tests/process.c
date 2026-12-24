#include "scheduler.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr,"process check at %d\n",__LINE__); return 1; } } while (0)
static unsigned visits[4], used;
static void first(void) { process_wait(3); }
static void second(void) { process_wait(2); }

static void step(Controller *c, bool yielding)
{
    if (!yielding) {
        if (used < 4) visits[used] = c->type;
        ++used;
        c->entry();
    }
}

int main(void)
{
    process_init(step);
    FighterMedia bank = {0}, other = {0};
    bank.palette[1] = 7;
    int one = retain_palette(&bank), two = retain_palette(&other);
    CHECK(one > 0 && two != one && two > 0 && palette_refs() == 2);
    bank.palette[1] = 9;
    CHECK(retain_palette(&bank) == one && palette_refs() == 3);
    CHECK(bank.bound_colors[1] == 7 && other.bound_colors[1] == 0);
    release_palette(one);
    CHECK(palette_active(one) == one);
    release_palette(one);
    CHECK(palette_active(one) == -1);
    CHECK(retain_palette(&bank) == one && bank.bound_colors[1] == 9);
    release_palette(one);
    release_palette(two);
    CHECK(!palette_refs());
    Controller *a = controller_clone_alloc(1, first);
    CHECK(a && controller_count == 1);
    g_current_controller = a;
    a->args[7] = 19;
    Controller *b = controller_clone_alloc(2, second);
    CHECK(b && b->args[7] == 19 && a->next == b);
    controller_remove(a);
    CHECK(controller_count == 2);
    for (int i = 0; i < 4; ++i) controller_dispatch();
    CHECK(used == 4 && visits[0] == 1 && visits[1] == 2 && visits[2] == 2 && visits[3] == 1);
    process_install(a, second);
    CHECK(a->wait_ticks == 1 && a->entry == second);
    controller_remove(b);
    controller_remove(a);
    CHECK(!controller_count && !controller_sentinel.next);
    g_current_controller = &controller_sentinel;
    for (int i = 0; i < 65; ++i) CHECK(controller_clone_alloc(7, first));
    CHECK(!controller_clone_alloc(7, first) && controller_count == 65);
    Actor *list = NULL, *x = actor_alloc(), *y = actor_alloc();
    CHECK(x && y && x != y && x->scale == 0x01000100 && x->field90 == 0xffff);
    x->layer = 1;
    y->layer = 2;
    actor_list_insert(x, &list);
    actor_list_insert(y, &list);
    CHECK(list == y && y->next == x);
    actor_list_remove(y, &list);
    CHECK(list == x && actor_alloc() == y && !y->layer && !y->next);
    for (int i = 0; i < 6; ++i) CHECK(actor_alloc());
    CHECK(!actor_alloc());
    return 0;
}
