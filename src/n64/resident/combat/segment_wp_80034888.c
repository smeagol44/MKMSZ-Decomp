#include "contact_bounds.h"
extern int player_floor_test(void);
extern u16 field_800C0938;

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
