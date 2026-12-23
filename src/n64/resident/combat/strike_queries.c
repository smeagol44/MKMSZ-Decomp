/* Reading strike records and testing their contact. */
#include "contact_bounds.h"
#include "actors.h"
#include "player_input.h"

extern int player_floor_test(void);
extern u16 field_800C0938;
extern void critical_enter_stub(void);
extern void critical_leave_stub(void);
typedef struct Strike Strike;
extern u16 strike_test_volumes(Strike *hit, u16 query);
extern void gameplay_sfx_wrapper(int, int, int);
extern int earth_boss_active;
extern int prison_bridge_boss_active;
extern byte bridge_boss_active;
extern short field_8010BCE8;
extern u16 field_80111EA6;
extern u16 **strike_lists_by_kind[];
extern u16 strike_query(int a, u16 b);

short strike_query_index(u16 index)
{
    if (strike_query(strike_lists_by_kind[g_current_controller->actor->kind][index], 0) == 0x4000)
        return (short)index;
    return -1;
}

int linked_block_input_test(void)
{
    if (*g_current_controller->opponent->input & 8) return 0x8000;
    return 0x4000;
}

u16 strike_query(int a, u16 b)
{
    field_8010BCE8 = -1;
    if (earth_boss_active || prison_bridge_boss_active || bridge_boss_active)
        return field_80111EA6 = strike_test_volumes((Strike *)a, b);
    critical_enter_stub();
    critical_leave_stub();
    field_80111EA6 = strike_test_volumes((Strike *)a, b);
    critical_enter_stub();
    critical_leave_stub();
    if (field_8010BCE8 >= 0) gameplay_sfx_wrapper(field_8010BCE8, 0, 0x40);
    return field_80111EA6;
}

/* The collision caller links the attacker to the player before this
 * test. The AI also calls it with flags zero. Preserve the independent
 * actor (+63C) and controller (+640) loads and the floor test on PLAYER. */
int strike_test_input_block(short *variant, int flags)
{
    *variant = 0;
    if (field_800C0938) return 0x4000;
    if (g_current_controller == g_player_controller) return 0x4000;
    if (player_floor_test() == 0x8000) return 0x4000;
    if (g_current_controller->opponent_actor->flags & 4) return 0x4000;
    if ((u16)linked_block_input_test() == 0x4000) return 0x4000;
    /* Down wins before the strike flag is considered. */
    if (*g_current_controller->opponent->input & 0x4000) {
        *variant = 1;
        return 0x8000;
    }
    if (!(flags & STRIKE_BYPASS_STANDING_BLOCK)) return 0x8000;
    return 0x4000;
}

void strike_store_record_pointer(u16 index)
{
    Controller *c = g_current_controller;
    c->input = strike_lists_by_kind[c->actor->kind][index];
}

u16 strike_test_contact_by_index(Actor *a, u16 index)
{
    return strike_query(strike_lists_by_kind[a->kind][index], 0);
}

int strike_target_is_airborne(void)
{
    Controller *c = g_current_controller;
    if (c->opponent_actor->y < c->opponent->floor_y) return 0x8000;
    return 0x4000;
}
