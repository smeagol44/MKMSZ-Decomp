#include "actors.h"
extern void monk_drop_weapon(Actor *);
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_hit_7_or_8(void);
extern void sfx_play_hit_5_or_6(void);
extern void reaction_run_launch(void);
extern void reaction_airborne_knockdown(void);

void reaction_sweep_fall_disarmed(void)
{
    monk_drop_weapon(g_current_controller->actor);
    sfx_play_hit_5_or_6();
    if (g_current_controller != g_player_controller)
    {
        sfx_play_hit_7_or_8();
    }
    reaction_preamble(0, (int) reaction_airborne_knockdown, 1, 0);
    reaction_run_launch();
}
