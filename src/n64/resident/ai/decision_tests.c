/* Yes-or-no tests that enemy decision tables call. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "restart.h"
#include "actors.h"

extern int actor_faces_player(void);
extern int decision_invert(int (*)());
extern void enemy_count_history_match(u16 value);
extern void enemy_store_opponent_history(Actor *);
extern int decision_test_player_special_class(void);
extern u32 controller_other_player_action(Controller *c);
extern int projectile_predicted_x(void);
extern Controller *find_projectile_controller(void);
extern int decision_store_player_velocity_y(void);
extern short difficulty;
extern Controller controller_sentinel;
extern u16 field_802C198A[];
extern u16 field_80111C60[];
extern int random_permille(int n);

int enemy_level_at_least_two(void)
{
    if (difficulty + g_current_controller->difficulty_bias < 2)
        return 0x4000;
    return 0x8000;
}

u16 enemy_level_chance(u16 *table) {
    short level = difficulty + g_current_controller->difficulty_bias;
    int n;
    if (level >= 10) n = table[9];
    else if (level >= 0) n = table[level];
    else n = table[0];
    return random_permille(n);
}

/* Consumers at 80008EC4, 80009420 and 80009528 all test the sign. */
int decision_store_player_velocity_y(void)
{
    return g_current_controller->arg0 = g_current_controller->opponent_actor->velocity_y;
}

int decision_test_not_facing_player(void)
{
    return decision_invert(actor_faces_player) & 0xFFFF;
}

int decision_test_player_falling(void)
{
    if ((int)g_current_controller->opponent_actor->velocity_y > 0) return 0x8000;
    return 0x4000;
}

int decision_test_player_height(short limit);

int decision_test_player_height_75(void)
{
    return decision_test_player_height(0x4B) & 0xFFFF;
}

int decision_test_player_height(short limit)
{
    Actor *a;
    Controller *c;
    int d;
    c = g_current_controller;
    a = c->opponent_actor;
    if ((int)a->velocity_y < 0) return 0x4000;
    d = c->opponent->floor_y - *(short *)&a->y;
    if (limit < d) return 0x4000;
    return 0x8000;
}

int decision_test_player_in_reaction(void) {
    if (controller_other_player_action(g_current_controller) == 0x503) return 0x8000;
    return 0x4000;
}

int decision_test_player_attacking(void)
{
    u32 t = controller_other_player_action(g_current_controller) & 0xFF00;
    if (t == 0x100 || t == 0x200) return 0x8000;
    return 0x4000;
}

int decision_test_no_special_or_near_110(void)
{
    int a, b;
    if ((u16)decision_test_player_special_class() == 0x4000) return 0x8000;
    a = g_current_controller->actor->x >> 8;
    b = g_player_controller->actor->x >> 8;
    if (((a - b) < 0 ? (b - a) : (a - b)) < 0x6E) return 0x8000;
    return 0x4000;
}

int decision_test_no_special_or_near_150(void)
{
    int a, b;
    if ((u16)decision_test_player_special_class() == 0x4000) return 0x8000;
    a = g_current_controller->actor->x >> 8;
    b = g_player_controller->actor->x >> 8;
    if (((a - b) < 0 ? (b - a) : (a - b)) < 0x96) return 0x8000;
    return 0x4000;
}

int decision_invert(int (*f)(void)) {
    if ((f() & 0xFFFF) == 0x8000) return 0x4000;
    return 0x8000;
}

int decision_test_player_landing_106(void)
{
    if (decision_store_player_velocity_y() < 0) return 0x4000;
    if (g_current_controller->opponent->floor_y - (short)(g_current_controller->opponent_actor->y >> 16) >= 0x6A) return 0x4000;
    return 0x8000;
}

int decision_test_no_projectile(void) {
    if (!find_projectile_controller()) return 0x8000;
    return 0x4000;
}

Controller *find_projectile_controller(void)
{
    Controller *c;
    g_current_controller->arg1 = (struct Pickup *)0x700;
    for (c = controller_sentinel.next; c; c = c->next) {
        if ((c->type & 0xFF00) == 0x700)
            break;
    }
    return c;
}

int decision_test_projectile_exists(void)
{
    if (!find_projectile_controller()) return 0x4000;
    return 0x8000;
}

int decision_test_projectile_near(void)
{
    if (((projectile_predicted_x() - g_current_controller->actor->x) < 0
             ? (g_current_controller->actor->x - projectile_predicted_x())
             : (projectile_predicted_x() - g_current_controller->actor->x)) > 0x1A400)
        return 0x4000;
    return 0x8000;
}

int projectile_predicted_x(void)
{
    Controller *c = find_projectile_controller();
    Actor *a;
    u16 *in;
    if (!c) return 10000;
    a = c->actor;
    in = c->input;
    g_current_controller->args[1] = a->x;
    g_current_controller->args[0] = in[0] << 8;
    g_current_controller->args[2] = in[2] << 8;
    if (a->render & 0x10) {
        g_current_controller->args[0] = -g_current_controller->args[0];
        g_current_controller->args[2] = -g_current_controller->args[2];
    }
    g_current_controller->args[1] += g_current_controller->args[0];
    return g_current_controller->args[1] += g_current_controller->args[2];
}

int decision_test_player_low_61(void) {
    Controller *c = g_current_controller;
    if (c->opponent->floor_y - *(short *)&c->opponent_actor->y >= 0x3D) return 0x4000;
    return 0x8000;
}

int decision_test_player_special_class(void) {
    if ((controller_other_player_action(g_current_controller) & 0xFF00) == 0x200) return 0x8000;
    return 0x4000;
}

int enemy_count_repeated_action(u16 value)
{
    enemy_store_opponent_history(g_current_controller->actor);
    g_current_controller->args[1] = 0;
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    enemy_count_history_match(value);
    if (!g_current_controller->args[1]) return 2;
    return 1;
}

void enemy_count_history_match(u16 value)
{
    if (*(u16 *)g_current_controller->arg0 == value) g_current_controller->args[1]++;
    g_current_controller->arg0 += 2;
}

void enemy_store_opponent_history(Actor *a) {
    if (player_actor != a) g_current_controller->arg0 = (int)field_802C198A;
    else g_current_controller->arg0 = (int)field_80111C60;
}
