/* Tests of the current controller against buttons and input history. */
#include "actors.h"
#include "player_input.h"
#include "motion_status.h"

extern volatile u32 game_clock;
extern u16 rapid_jump_count;
extern u32 last_jump_time;
extern int controller_test_input(Controller *, int);
extern void controller_wait(int ticks);
extern u16 second_pad_buttons[];
extern void controller_exit_current(void);
extern void install_action(Controller *p, Process entry);
extern Actor *second_fighter_actor;
extern u16 input_action_buttons(void);
extern int controller_opponent_side(Controller *);
extern u32 second_press_ring[];
extern u32 player_press_ring[];
extern u32 second_direction_ring[];
extern u32 player_direction_ring[];
extern u16 player_buttons;
u32 input_history_step_back(u32 *index, u32 *table);

void input_append_history(int id, u32 *buf) {
    u32 n = buf[0];
    buf[n] = (id << 16) | (game_clock & 0xFFFF);
    n++;
    if (n >= 23) n = 1;
    buf[0] = n;
}

void input_count_rapid_jumps(void)
{
    u32 *last = &last_jump_time;
    if ((int)(game_clock - *last) < 0x41) rapid_jump_count++;
    *last = game_clock;
}

int player_test_block_input(void)
{
    if (*g_current_controller->input & 8) return 0x8000;
    return 0x4000;
}

u16 controller_test_toward_input(Controller *c) {
    return controller_test_input(c, (controller_opponent_side(c) & 0xFFFF) == 0x8000 ? 0x2000 : 0x8000);
}

int controller_test_back_input(Controller *c)
{
    return controller_test_input(c, (c->actor->render & 0x10) ? 0x2000 : 0x8000) & 0xFFFF;
}

int controller_test_input(Controller *c, int mask) { if (*c->input & mask) return 0x8000; return 0x4000; }

/* Compare each sample with the dispatcher's entry sample at +688.
 * A negative index suppresses further checks, but sampling continues. */
int combo_wait_for_press(u16 count, int index)
{
    int sample;
    do {
        controller_wait(1);
        if (index >= 0)
            index = strike_query_index(index);
        sample = input_history_peek_previous();
        g_current_controller->arg0 = sample;
        if (sample != g_current_controller->field688)
            return 0x8000;
    } while (--count);
    return 0x4000;
}

/* The four direct run checks pass the actor. This code selects the input
 * from the controller type alone. */
int input_test_run(Actor *unused)
{
    u16 *input = second_pad_buttons;
    if (g_current_controller->type == 1)
        input = &second_pad_buttons[1];
    if (!(*input & 4))
        return 0x4000;
    return 0x8000;
}

int input_test_extra_buttons(Actor *a, u16 m1, u16 m2)
{
    u16 mask = m1;
    if (a == second_fighter_actor)
        mask = m2;
    if (~mask & input_action_buttons())
        return 2;
    return 1;
}

void input_install_owner_action(u16 mode, Process entry)
{
    Controller *c;
    u16 r;
    switch (mode) {
    case 0:
        c = g_current_controller;
        g_current_controller = c->field68C;
        r = controller_motion_status(g_current_controller->actor);
        if (g_current_controller->actor == player_actor)
            { int m; r = g_player_controller->airborne_ticks; r |= g_player_controller->rope_attached; m = -((g_player_controller->field69C & 0x100) == 0); r &= m; }
        g_current_controller = c;
        if (r)
            controller_exit_current();
        break;
    case 1:
        c = g_current_controller->field68C;
        if (c->control_flags & 0x1C)
            controller_exit_current();
        break;
    }
    install_action(g_current_controller->field68C, entry);
    controller_exit_current();
}

int combo_test_facing_left(void)
{
    if (g_current_controller->actor->render & 0x10) return 0x8000;
    return 0x4000;
}

int combo_test_facing_right(void)
{
    if (g_current_controller->actor->render & 0x10) return 0x4000;
    return 0x8000;
}

int combo_match_side_input(u16 who, u16 mask, u16 *seq)
{
    u32 frame = game_clock;
    u32 last = 0;
    u32 f2 = frame;
    u16 limit;
    u32 want;
    u32 index;
    u32 *table;
    volatile u16 *b; volatile u16 *c;
    if (!who) {
        if (((b = &player_buttons), *b & 0xFC) & ~mask) return 0x4000;
    } else {
        if (((c = &second_pad_buttons), *c & 0xFC) & ~mask) return 0x4000;
    }
    limit = *seq++;
    if (!limit) return 0x8000;
    if (*seq >= 6) {
        table = !who ? player_direction_ring : second_direction_ring;
        index = !who ? player_direction_ring[0] : second_direction_ring[0];
    } else {
        table = !who ? player_press_ring : second_press_ring;
        index = !who ? player_press_ring[0] : second_press_ring[0];
    }
    for (;;) {
        want = *seq++;
        if (!want) {
            if ((u16)f2 - (u32)(u16)last > limit) return 0x4000;
            return 0x8000;
        }
        last = input_history_step_back(&index, table);
        if (want != last >> 16) break;
    }
    return 0x4000;
}
