#include "actors.h"
extern void gameplay_sfx_wrapper(int, int, int);
extern int random_permille(int);
extern signed char sfx_pan_from_view(void);
void sfx_play_player_2_or_1d(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 2 : 0x1D, 0, sfx_pan_from_view());
}
