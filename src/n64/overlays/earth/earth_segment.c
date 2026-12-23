#include "action_calls.h"
extern u16 usable_key_mask;
extern void fighter_land_vertical_jump(void);
extern void fighter_land_directional_jump(void);

/* Trigger slots 7..9 pass a scene record index in a0. Their targets
 * replace the use mask for this scan. The item handlers at 800720F0,
 * 8007213C and 80072188 commit the matching bits only on actual use. */
enum {
    EARTH_USE_SQUARE = 1,
    EARTH_USE_FOUR_SQUARES = 2,
    EARTH_USE_TRIANGLE = 4
};

void earth_allow_square_use(int unused_index)
{
    usable_key_mask = EARTH_USE_SQUARE;
}

void earth_allow_four_squares_use(int unused_index)
{
    usable_key_mask = EARTH_USE_FOUR_SQUARES;
}

void earth_allow_triangle_use(int unused_index)
{
    usable_key_mask = EARTH_USE_TRIANGLE;
}

void earth_player_land_on_pillar(void)
{
    g_player_controller->airborne_ticks = 0;
    if (g_player_controller->action == 0x308)
{
        fighter_land_directional_jump();
    } else {
        fighter_land_vertical_jump();
    }
    action_exit(player_actor);
}
